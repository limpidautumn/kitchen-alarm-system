#ifndef APP_SERIAL_TICK_HPP
#define APP_SERIAL_TICK_HPP

#include <cassert>
#include <cstdint>

#include "etl/integral_limits.h"
#include "etl/type_traits.h"

namespace app {

// Wrap-safe arithmetic for a free-running unsigned counter.
//
// The result is only meaningful while the real elapsed time is less than half
// of the counter period.
template <typename T>
class SerialTick {
  static_assert(etl::is_unsigned_v<T>, "T must be unsigned");

 public:
  static constexpr T kHalf = T{1} << (etl::integral_limits<T>::bits - 1);

  // True when `now` is at or after `reference` in serial-counter order.
  [[nodiscard]] static constexpr bool HasReached(const T now,
                                                 const T reference) noexcept {
    return static_cast<T>(now - reference) < kHalf;
  }

  // Elapsed time from `then` to `now`, modulo the counter period.
  [[nodiscard]] static constexpr T Elapsed(const T now, const T then) noexcept {
    return static_cast<T>(now - then);
  }

  // Deadline `delay` ticks after `now`.
  [[nodiscard]] static constexpr T Deadline(const T now,
                                            const T delay) noexcept {
    assert(delay < kHalf);
    return static_cast<T>(now + delay);
  }
};

using Tick = SerialTick<uint32_t>;

}  // namespace app

#endif
