#ifndef APP_PENDING_HPP
#define APP_PENDING_HPP

#include <cstddef>
#include <cstdint>

#include "error.hpp"
#include "etl/array.h"
#include "etl/delegate.h"
#include "interrupt_guard.hpp"
#include "serial_tick.hpp"
#include "time_base.hpp"

namespace app {

// A fixed-capacity queue of delayed callbacks.
//
// `Push` and `Remove` may be called from interrupt context or `app::Loop`;
// `Run` is `app::Loop` only. Shared state is protected by `InterruptGuard`;
// callbacks always run with interrupts enabled.
//
// Delays must be less than 0x80000000 microseconds (about 35.8 minutes), and
// `Run` must be called at least that often.
template <size_t kMaxPending>
class Pending {
 public:
  using Callback = etl::delegate<void()>;

  struct Task {
    Callback callback;
    uint32_t deadline;
  };

  // Advisory only: an interrupt may fill the queue after this check.
  [[nodiscard]] bool Full() const noexcept {
    const InterruptGuard guard;
    return top_left_ == top_right_;
  }

  // May be called from interrupt context or `app::Loop`.
  void PushWithDelay(const Callback& callback, uint32_t delay_us) {
    PushWithExecTime(callback, time_base.Deadline(delay_us));
  }

  // May be called from interrupt context or `app::Loop`.
  void PushWithExecTime(const Callback& callback, uint32_t deadline_us) {
    const InterruptGuard guard;
    if (top_left_ == top_right_) Error::Fatal();
    tasks_[top_left_].callback = callback;
    tasks_[top_left_].deadline = deadline_us;
    ++top_left_;
  }

  // May be called from interrupt context or `app::Loop`.
  void Remove(const Callback& callback) {
    const InterruptGuard guard;

    for (size_t i = top_left_ - 1; ~i; --i) {
      if (tasks_[i].callback != callback) continue;
      tasks_[i] = tasks_[--top_left_];
    }

    for (size_t i = top_right_; i < kMaxPending; ++i) {
      if (tasks_[i].callback != callback) continue;
      tasks_[i] = tasks_[top_right_++];
    }
  }

  // `app::Loop` only.
  void Run() {
    {
      const uint32_t now = time_base.Now();
      const InterruptGuard guard;

      for (size_t i = 0; i < top_left_;) {
        if (!Tick::HasReached(now, tasks_[i].deadline)) {
          ++i;
          continue;
        }

        Task task = tasks_[i];
        tasks_[i] = tasks_[--top_left_];
        tasks_[--top_right_] = task;
      }
    }

    for (Callback callback; Pop(callback);) callback.call_if();
  }

 private:
  bool Pop(Callback& callback) noexcept {
    const InterruptGuard guard;
    if (top_right_ == kMaxPending) return false;
    callback = tasks_[top_right_++].callback;
    return true;
  }

  // A double-ended stack: [0, top_left_) holds tasks that are not yet due,
  // while [top_right_, kMaxPending) holds tasks that are due.
  etl::array<Task, kMaxPending> tasks_;
  size_t top_left_ = 0;
  size_t top_right_ = kMaxPending;
};

}  // namespace app

#endif
