#ifndef APP_INPUT_HPP
#define APP_INPUT_HPP

#include <cassert>
#include <cstdint>

#include "etl/delegate.h"
#include "etl/integral_limits.h"
#include "stm32f0xx_hal.h"
#include "time_base.hpp"
#include "timeout_checker.hpp"

namespace app {

/// @brief Debounced digital input on an EXTI line.
///
/// Contract:
/// - Setup() once before Poll().
/// - Call Poll() periodically from the main loop; the time base must be running
/// for debounce timing.
/// - Call HandleInterrupt() from HAL_GPIO_EXTI_Callback, once per IRQ.
/// - CubeMX enables the EXTI line and its NVIC IRQ.
/// - Read() and Poll() are main-loop only.
/// @tparam kPortBase GPIO port base address, e.g. GPIOA_BASE.
/// @tparam kPin Single GPIO_PIN_x mask.
/// @tparam kDebounceUs Debounce window in microseconds; must be at most
/// UINT16_MAX / 2.
template <uintptr_t kPortBase, uint16_t kPin, uint16_t kDebounceUs>
class DebouncedDigitalInput {
 public:
  static_assert(kPin != 0 && (kPin & (kPin - 1)) == 0,
                "kPin must be a single GPIO_PIN_x mask");
  static_assert(kPin <= GPIO_PIN_15, "kPin must be a port pin");
  static_assert(kDebounceUs > 0 && kDebounceUs < 0x8000,
                "debounce must fit the 16-bit microsecond time base");

  DebouncedDigitalInput() = delete;

  /// @brief Latches the initial level. Call once.
  static void Setup() noexcept { state_.stable = RawRead(); }

  /// @brief Returns the debounced level. Main loop only. True means high.
  [[nodiscard]] static bool Read() noexcept { return state_.stable; }

  /// @brief Advances the debounce state machine. Main loop only.
  static void Poll() noexcept {
    // Edge detected.
    if (state_.edge) {
      RestartDebounce();
      return;
    }
    // No edge pending.
    if (!state_.waiting) return;
    // Still inside the window.
    if (!state_.timeout.IsTimedOut()) return;

    // Window elapsed: sample the pin, then make sure no edge raced the sample.
    state_.waiting = false;
    const bool level = RawRead();
    // An edge during the sample restarts the window; discard the sample.
    if (state_.edge) {
      RestartDebounce();
      return;
    }
    // Sample is valid; commit the changes.
    state_.stable = level;
  }

  /// @brief Records an edge. Call from HAL_GPIO_EXTI_Callback.
  static void HandleInterrupt(uint16_t pin) noexcept {
    if (pin == kPin) state_.edge = true;
  }

 private:
  using Timeout = TimeoutChecker<TimeBase16::Now, kDebounceUs>;

  /// @brief Debounce state shared by the main loop and the ISR.
  struct State {
    Timeout timeout{};           ///< Debounce window timer.
    bool stable;                 ///< Debounced level; true means high.
    bool waiting = false;        ///< True while a window is pending.
    volatile bool edge = false;  ///< Set by the ISR, consumed by Poll().
  };

  // Consumes one pending edge and starts a new debounce window.
  // Not critical-section protected: the window restarts anyway.
  static void RestartDebounce() noexcept {
    state_.edge = false;
    state_.timeout.Reset();
    state_.waiting = true;
  }

  [[nodiscard]] static bool RawRead() noexcept {
    return (reinterpret_cast<GPIO_TypeDef*>(kPortBase)->IDR & kPin) != 0;
  }

  static inline State state_{};
};

// How encoder positions outside [0, count_limit) are handled.
enum class EncoderOverflowMethod : uint8_t {
  kWrap,  // Wrap modulo count_limit.
  kClamp  // Clamp to [0, count_limit).
};

// Configuration for IncrementalEncoderInput.
struct EncoderConfig {
  // Position range is [0, count_limit). Must be > 0.
  uint16_t count_limit = 1;
  // Overflow handling for positions outside the range.
  EncoderOverflowMethod overflow_method = EncoderOverflowMethod::kClamp;
};

// Polls an incremental encoder and maintains its absolute position. Provides
// methods for position, configuration, and callbacks.
//
// All operations must be called only from the main-loop context (app::Loop),
// except GetPosition(), which is read-only and may be called from any context.
//
// Before using GetPosition() or the callback, call SetConfig(config, position)
// once. SetPosition() can then update it.
template <uintptr_t kTimerBase>
class IncrementalEncoderInput {
 public:
  using Callback = etl::delegate<void(uint16_t)>;

  IncrementalEncoderInput() = delete;

  // Main loop only. Starts the timer and latches CNT.
  // Contract: the timer is fully initialized by CubeMX.
  static void Setup() noexcept {
    Timer()->CR1 |= TIM_CR1_CEN;
    last_count_ = RawRead();
  }

  // Main loop only. Sets the configuration and absolute position. Requires
  // config.count_limit != 0 and position < config.count_limit; asserts
  // otherwise. Invokes the callback immediately if the position changes.
  static void SetConfig(const EncoderConfig& config,
                        uint16_t position) noexcept {
    assert(config.count_limit != 0);
    config_ = config;
    SetPosition(position);
  }

  // Main loop only. Sets the position-change callback.
  static void SetCallback(const Callback& callback) noexcept {
    callback_ = callback;
  }

  // Main loop only. Sets the absolute position. Requires
  // position < config_.count_limit; asserts otherwise. Notifies on change.
  static void SetPosition(uint16_t position) noexcept {
    assert(position < config_.count_limit);
    Commit(position);
  }

  // Returns the current absolute position. Read-only; may be called from any
  // context. Valid only after SetConfig().
  [[nodiscard]] static uint16_t GetPosition() noexcept { return position_; }

  // Main loop only. Samples the timer and updates the absolute position.
  static void Poll() noexcept {
    const uint16_t count = RawRead();
    uint16_t position = count - last_count_ + position_;
    last_count_ = count;
    HandleOverflow(position);
    Commit(position);
  }

 private:
  static void Commit(uint16_t position) noexcept {
    if (position_ == position) return;
    position_ = position;
    callback_.call_if(position);
  }

  [[nodiscard]] static TIM_TypeDef* Timer() noexcept {
    return reinterpret_cast<TIM_TypeDef*>(kTimerBase);
  }

  [[nodiscard]] static uint16_t RawRead() noexcept { return Timer()->CNT; }

  // Uses a boundary to distinguish direction.
  // Assumes |delta| < 32768 - count_limit / 2.
  static void HandleOverflow(uint16_t& x) {
    constexpr uint16_t kHalf = 1 << (etl::integral_limits<uint16_t>::bits - 1);

    if (x < config_.count_limit) return;  // No overflow occurred.

    // [count_limit, boundary): Overflow in the positive direction.
    // [boundary, UINT16_MAX): Overflow in the negative direction.
    const uint16_t boundary = kHalf + (config_.count_limit >> 1);

    switch (config_.overflow_method) {
      case EncoderOverflowMethod::kWrap:
        if (x < boundary) {
          x -= config_.count_limit;
        } else {
          x += config_.count_limit;
        }
        if (x < config_.count_limit) return;
        [&]() [[gnu::noinline]] {
          if (x < boundary) {
            x = static_cast<uint16_t>(x % config_.count_limit);
          } else {
            const uint16_t rem =
                static_cast<uint16_t>(-x) % config_.count_limit;
            x = static_cast<uint16_t>(rem ? config_.count_limit - rem : 0);
          }
        }();
        break;
      case EncoderOverflowMethod::kClamp:
        x = (x < boundary) ? config_.count_limit - 1 : 0;
        break;
    }
  }

  static inline uint16_t last_count_ = 0;
  static inline EncoderConfig config_ = {};
  static inline uint16_t position_ = 0;  // in [0, count_limit_)
  static inline Callback callback_ = {};
};

}  // namespace app

#endif
