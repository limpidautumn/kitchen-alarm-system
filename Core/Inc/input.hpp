#ifndef APP_INPUT_HPP
#define APP_INPUT_HPP

#include <cstdint>

#include "error.hpp"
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
/// @tparam kOnChange Optional no-argument callback invoked after a level
/// change. Runs in the main-loop context.
template <uintptr_t kPortBase, uint16_t kPin, uint16_t kDebounceUs,
          auto kOnChange = nullptr>
class DebouncedDigitalInput {
 public:
  static_assert(kPin != 0 && (kPin & (kPin - 1)) == 0,
                "kPin must be a single GPIO_PIN_x mask");
  static_assert(kPin <= GPIO_PIN_15, "kPin must be a port pin");
  static_assert(kDebounceUs > 0 && kDebounceUs < 0x8000,
                "debounce must fit the 16-bit microsecond time base");
  static_assert(
      kOnChange == nullptr || requires { kOnChange(); },
      "kOnChange must be callable with no arguments");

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
    if (level == state_.stable) return;
    state_.stable = level;
    NotifyChange();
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

  // Invokes kOnChange when configured.
  static void NotifyChange() noexcept {
    if constexpr (kOnChange != nullptr) kOnChange();
  }

  static inline State state_{};
};

/// @brief How encoder positions outside [0, count_limit) are handled.
enum class EncoderOverflowMethod : uint8_t {
  kWrap,  ///< Wrap modulo count_limit.
  kClamp  ///< Clamp to [0, count_limit).
};

/// @brief Configuration for IncrementalEncoderInput.
struct EncoderConfig {
  /// @brief Upper bound of the position range [0, count_limit).
  /// @note Must be > 0.
  uint16_t count_limit = 1;
  /// @brief Overflow handling for positions outside the range.
  EncoderOverflowMethod overflow_method = EncoderOverflowMethod::kClamp;
};

/// @brief Polls an incremental encoder and maintains its absolute position.
///
/// Provides methods for position and configuration.
/// @note All operations must be called from the main-loop context (app::Loop).
/// @pre Call SetConfig(config, position) once before GetPosition().
/// SetPosition() can then update it.
/// @tparam kTimerBase Timer peripheral base address.
/// @tparam kOnChange Optional no-argument callback invoked after a position
/// change. Runs in the main-loop context. Never called by SetConfig() and
/// SetPosition().
template <uintptr_t kTimerBase, auto kOnChange = nullptr>
class IncrementalEncoderInput {
 public:
  static_assert(
      kOnChange == nullptr || requires { kOnChange(); },
      "kOnChange must be callable with no arguments");

  IncrementalEncoderInput() = delete;

  /// @brief Starts the timer and latches CNT.
  /// @note Main-loop only.
  /// @pre Timer is fully initialized by CubeMX.
  static void Setup() noexcept {
    Timer()->CR1 |= TIM_CR1_CEN;
    last_count_ = RawRead();
  }

  /// @brief Sets the configuration and absolute position.
  /// @param config Encoder configuration; count_limit must be non-zero.
  /// @param position Initial absolute position; must be < config.count_limit.
  /// @note Main-loop only.
  static void SetConfig(const EncoderConfig& config,
                        uint16_t position) noexcept {
    if (config.count_limit == 0) Error::Fatal();
    config_ = config;
    SetPosition(position);
  }

  /// @brief Sets the absolute position.
  /// @param position Absolute position; must be < config_.count_limit.
  /// @note Main-loop only.
  static void SetPosition(uint16_t position) noexcept {
    if (position >= config_.count_limit) Error::Fatal();
    position_ = position;
  }

  /// @brief Returns the current absolute position.
  /// @return Current absolute position.
  /// @note Read-only; Main-loop only.
  /// @pre SetConfig() has been called.
  [[nodiscard]] static uint16_t GetPosition() noexcept { return position_; }

  /// @brief Samples the timer and updates the absolute position.
  /// @note Main-loop only.
  static void Poll() noexcept {
    const uint16_t count = RawRead();
    uint16_t position = count - last_count_ + position_;
    last_count_ = count;
    HandleOverflow(position);
    if (position == position_) return;
    position_ = position;
    NotifyChange();
  }

 private:
  [[nodiscard]] static TIM_TypeDef* Timer() noexcept {
    return reinterpret_cast<TIM_TypeDef*>(kTimerBase);
  }

  [[nodiscard]] static uint16_t RawRead() noexcept { return Timer()->CNT; }

  // Invokes kOnChange when configured.
  static void NotifyChange() noexcept {
    if constexpr (kOnChange != nullptr) kOnChange();
  }

  /// @brief Adjusts a position value for encoder overflow.
  ///
  /// Uses a boundary to distinguish direction.
  /// @param x Position value to adjust in place.
  /// @pre |delta| < 32768 - count_limit / 2.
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

  // Last sampled raw timer count.
  static inline uint16_t last_count_ = 0;
  // Encoder configuration.
  static inline EncoderConfig config_ = {};
  // Absolute position in [0, count_limit).
  static inline uint16_t position_ = 0;
};

}  // namespace app

#endif
