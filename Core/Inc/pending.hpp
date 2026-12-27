#ifndef APP_PENDING_HPP
#define APP_PENDING_HPP

#include <cstddef>
#include <cstdint>

#include "error.hpp"
#include "etl/array.h"
#include "etl/delegate.h"
#include "interrupt_guard.hpp"
#include "serial_tick.hpp"
#include "stm32f0xx_hal.h"
#include "time_base.hpp"

namespace app {

// A fixed-capacity queue of delayed callbacks.
//
// `kNow` is the time base: any callable returning an unsigned tick, for example
// `HAL_GetTick` (1 ms, 32-bit) or `TimeBase16::Now` (1 us, 16-bit). `TickType`
// and the delay unit follow its return type.
//
// `Push*` and `Remove` may be called from interrupt context or `app::Loop`;
// `Run` is `app::Loop` only. The shared indices are protected by
// `InterruptGuard`; callbacks always run with interrupts enabled.
//
// A delay must be less than half the tick period, and `Run` must be called at
// least that often.
template <auto kNow, size_t kMaxPending>
class Pending {
 public:
  using Callback = etl::delegate<void()>;
  using TickType = decltype(kNow());

  // `delay` is in ticks of `kNow`.
  // May be called from interrupt context or `app::Loop`.
  void PushWithDelay(const Callback& callback, const TickType& delay) {
    PushWithExecTime(callback, SerialTick<TickType>::Deadline(kNow(), delay));
  }

  // `deadline` is an absolute tick of `kNow`.
  // May be called from interrupt context or `app::Loop`.
  void PushWithExecTime(const Callback& callback, const TickType& deadline) {
    const InterruptGuard guard;
    if (top_left_ == top_right_) Error::Fatal();
    tasks_[top_left_].callback = callback;
    tasks_[top_left_].deadline = deadline;
    ++top_left_;
  }

  // May be called from interrupt context or `app::Loop`.
  void Remove(const Callback& callback) {
    const InterruptGuard guard;

    for (size_t i = top_left_; i-- > 0;) {
      if (tasks_[i].callback == callback) tasks_[i] = tasks_[--top_left_];
    }

    for (size_t i = top_right_; i < kMaxPending; ++i) {
      if (tasks_[i].callback == callback) tasks_[i] = tasks_[top_right_++];
    }
  }

  // `app::Loop` only.
  void Run() {
    const TickType now = kNow();
    {
      const InterruptGuard guard;
      for (size_t i = 0; i < top_left_;) {
        if (!SerialTick<TickType>::HasReached(now, tasks_[i].deadline)) {
          ++i;
          continue;
        }
        const Callback callback = tasks_[i].callback;
        tasks_[i] = tasks_[--top_left_];
        tasks_[--top_right_].callback = callback;
      }
    }
    for (Callback callback; Pop(callback);) callback.call_if();
  }

 private:
  struct Task {
    Callback callback;
    TickType deadline;
  };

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

// Degenerate form: `kNow == nullptr`. No clock, no deadline. `Push` enqueues a
// callback and `Run` drains the queue, executing every callback.
template <size_t kMaxPending>
class Pending<nullptr, kMaxPending> {
 public:
  using Callback = etl::delegate<void()>;

  // May be called from interrupt context or `app::Loop`.
  void Push(const Callback& callback) {
    const InterruptGuard guard;
    if (top_ == kMaxPending) Error::Fatal();
    tasks_[top_++] = callback;
  }

  // May be called from interrupt context or `app::Loop`.
  void Remove(const Callback& callback) {
    const InterruptGuard guard;
    for (size_t i = top_; i-- > 0;) {
      if (tasks_[i] == callback) tasks_[i] = tasks_[--top_];
    }
  }

  // `app::Loop` only.
  void Run() {
    Callback callback;
    while (true) {
      {
        const InterruptGuard guard;
        if (top_ == 0) return;
        callback = tasks_[--top_];
      }
      callback.call_if();
    }
  }

 private:
  etl::array<Callback, kMaxPending> tasks_;
  size_t top_ = 0;
};

// // Long delays with 1 ms resolution (at most 596.5 h).
// inline Pending<HAL_GetTick, 8> pending_ms;
//
// // Short, precise delays with 1 us resolution (at most 32.7 ms).
// inline Pending<TimeBase16::Now, 8> pending_us;
//
// // No delay; Run() drains all queued callbacks (LIFO).
// inline Pending<nullptr, 2> pending_asap;

}  // namespace app

#endif
