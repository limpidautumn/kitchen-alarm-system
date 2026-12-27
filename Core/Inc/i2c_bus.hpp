#ifndef APP_I2C_BUS_HPP
#define APP_I2C_BUS_HPP

#include <cstddef>
#include <cstdint>

#include "etl/tuple.h"
#include "etl/type_traits.h"
#include "etl/utility.h"
#include "interrupt_guard.hpp"
#include "stm32f0xx_hal.h"
#include "stm32f0xx_hal_i2c.h"
#include "timeout_checker.hpp"

namespace app {

namespace internal_i2c {

/// @brief Short busy-wait delay for bit-banged I2C timing.
/// @note Approximately 6 us at 48 MHz; exact timing is not critical.
inline void I2cBusDelay() noexcept {
  for (int i = 0; i < 50; ++i) __NOP();
}

// Hard-code the pinout of I2cBusClear() to a single part, so fail fast.
#if !defined(STM32F030x6)
#error "This module targets the STM32F030F4P6 (STM32F030x4) only."
#endif

/// @brief Recover a stuck I2C1 bus on PA9 (SCL) and PA10 (SDA).
///
/// Reconfigures the pins as open-drain GPIOs, generates nine SCL clocks so a
/// slave can release SDA, then issues a STOP condition and releases the bus.
///
/// @param instance I2C peripheral instance. Only I2C1 is supported.
/// @note Requires external pull-ups on SCL and SDA.
inline void I2cBusClear(I2C_TypeDef* instance) noexcept {
  if (instance != I2C1) return;  // Only I2C1 is mapped here.

  constexpr uint16_t kSclPin = GPIO_PIN_9;
  constexpr uint16_t kSdaPin = GPIO_PIN_10;

  GPIO_InitTypeDef gpio = {};
  gpio.Pin = kSclPin | kSdaPin;
  gpio.Mode = GPIO_MODE_OUTPUT_OD;
  gpio.Pull = GPIO_NOPULL;
  gpio.Speed = GPIO_SPEED_FREQ_HIGH;
  __HAL_RCC_GPIOA_CLK_ENABLE();
  // Set ODR before switching to output to avoid a low glitch.
  HAL_GPIO_WritePin(GPIOA, gpio.Pin, GPIO_PIN_SET);
  HAL_GPIO_Init(GPIOA, &gpio);
  I2cBusDelay();

  // Nine clocks let a slave holding SDA finish its byte.
  for (int i = 0; i < 9; ++i) {
    HAL_GPIO_WritePin(GPIOA, kSclPin, GPIO_PIN_RESET);
    I2cBusDelay();
    HAL_GPIO_WritePin(GPIOA, kSclPin, GPIO_PIN_SET);
    I2cBusDelay();
  }

  // STOP: SCL low, SDA low, SCL high, SDA high.
  HAL_GPIO_WritePin(GPIOA, kSclPin, GPIO_PIN_RESET);
  I2cBusDelay();
  HAL_GPIO_WritePin(GPIOA, kSdaPin, GPIO_PIN_RESET);
  I2cBusDelay();
  HAL_GPIO_WritePin(GPIOA, kSclPin, GPIO_PIN_SET);
  I2cBusDelay();
  HAL_GPIO_WritePin(GPIOA, kSdaPin, GPIO_PIN_SET);
  I2cBusDelay();
}

/// @brief Lifecycle state of an I2C DMA task.
enum class I2cTaskState : uint8_t {
  kIdle,     ///< Idle, or completed successfully.
  kPending,  ///< Waiting to send, or transmitting.
  kFault,    ///< Transfer error.
};

}  // namespace internal_i2c

template <typename... Tasks>
class I2cBus;

/// @brief Base state for an I2C DMA task managed by I2cBus.
///
/// A task is configured with Configure() and submitted with Submit(), from the
/// main loop or from a completion callback. Because a callback may preempt the
/// main loop, the caller guarantees that at most one Configure() or Submit()
/// runs at a time, serializing them (for example by disabling interrupts) if
/// both contexts can reach the same task.
/// @tparam kOnDone Optional completion callback: a function taking no arguments
/// and returning void; pass nullptr (the default) for none. It is called once
/// per Submit() when the task stops being pending, and may run in interrupt
/// context or with interrupts disabled: return quickly, protect shared data
/// against races, and do not call I2cBus::Poll() or I2cBus::PollFromIsr().
template <auto kOnDone = nullptr>
class I2cTaskBase {
 public:
  /// @brief Task lifecycle state; see internal_i2c::I2cTaskState.
  using State = internal_i2c::I2cTaskState;

  /// @brief Marks this task pending if it is not already pending.
  /// @return true if accepted; false if the task is already pending.
  /// @note Call Configure() before the first Submit(). Call from the main loop
  /// or from a completion callback.
  bool Submit() noexcept {
    if (state_ == State::kPending) return false;
    state_ = State::kPending;
    return true;
  }

  /// @brief Returns the current task state.
  /// @note The bus updates it from interrupt context. Therefore, it is provided
  /// for reference only.
  [[nodiscard]] State state() const noexcept { return state_; }

 protected:
  template <typename... Tasks>
  friend class I2cBus;

  // Calls the completion callback.
  static void Notify() noexcept {
    if constexpr (kOnDone != nullptr) kOnDone();
  }

  // Current task state.
  State state_ = State::kIdle;
  // 7-bit I2C address of the target device, left-shifted by one
  uint8_t address_ = 0;
};

/// @brief DMA transmit task.
/// @tparam kOnDone Optional completion callback; see I2cTaskBase.
/// @note Call Configure() and Submit() as documented in I2cTaskBase.
template <auto kOnDone = nullptr>
class I2cTaskXmit : public I2cTaskBase<kOnDone> {
 public:
  /// @brief Configures the data-transmit task.
  /// @param address I2C address of the target device.
  /// @param data Buffer to send from; the caller must keep it valid while
  /// `state()` is `State::kPending`.
  /// @param data_size Buffer size, in bytes.
  /// @note Ignored while pending. Call from the main loop or from a completion
  /// callback; see I2cTaskBase.
  void Configure(uint8_t address, uint8_t* data, uint16_t data_size) noexcept {
    if (this->state_ == internal_i2c::I2cTaskState::kPending) return;
    this->address_ = address;
    data_ = data;
    data_size_ = data_size;
  }

 private:
  template <typename... Tasks>
  friend class I2cBus;

  // Performs the task's actual operation; called by I2cBus.
  HAL_StatusTypeDef Start(I2C_HandleTypeDef* hi2c) noexcept {
    return HAL_I2C_Master_Transmit_DMA(hi2c, this->address_, data_, data_size_);
  }

  // Length in bytes of the buffer pointed to by data_.
  uint16_t data_size_ = 0;
  // Storage for data to be sent; owned by the task initiator and must remain
  // valid while `state_` is `State::kPending`.
  uint8_t* data_ = nullptr;

  // Member order matters for alignment.
};

/// @brief DMA receive task.
/// @tparam kOnDone Optional completion callback; see I2cTaskBase.
/// @note Call Configure() and Submit() as documented in I2cTaskBase.
template <auto kOnDone = nullptr>
class I2cTaskRecv : public I2cTaskBase<kOnDone> {
 public:
  /// @brief Configures the data-receive task.
  /// @param address I2C address of the target device.
  /// @param data Buffer to receive to; the caller must keep it valid while
  /// `state()` is `State::kPending`.
  /// @param data_size Buffer size, in bytes.
  /// @note Ignored while pending. Call from the main loop or from a completion
  /// callback; see I2cTaskBase.
  void Configure(uint8_t address, uint8_t* data, uint16_t data_size) noexcept {
    if (this->state_ == internal_i2c::I2cTaskState::kPending) return;
    this->address_ = address;
    data_ = data;
    data_size_ = data_size;
  }

 private:
  template <typename... Tasks>
  friend class I2cBus;

  // Performs the task's actual operation; called by I2cBus.
  HAL_StatusTypeDef Start(I2C_HandleTypeDef* hi2c) noexcept {
    return HAL_I2C_Master_Receive_DMA(hi2c, this->address_, data_, data_size_);
  }

  // Length in bytes of the buffer pointed to by data_.
  uint16_t data_size_ = 0;
  // Storage for data to be received; owned by the task initiator and must
  // remain valid while `state_` is `State::kPending`.
  uint8_t* data_ = nullptr;

  // Member order matters for alignment.
};

/// @brief Cooperative I2C DMA task scheduler.
///
/// The caller guarantees that:
/// - Poll() runs in the main loop only;
/// - at most one PollFromIsr() runs at a time, so the bus state machine is
/// never re-entered.
///
/// @tparam Tasks Task types to schedule, I2cTaskXmit<...> or I2cTaskRecv<...>;
/// tuple order is priority.
template <typename... Tasks>
class I2cBus {
 public:
  static_assert(sizeof...(Tasks) > 0, "at least one task is required");
  static_assert(sizeof...(Tasks) <= 0xFE);

  /// @brief Constructs a bus around an STM32 I2C handle and registered tasks.
  /// @param hi2c HAL I2C handle; must outlive this object.
  /// @param tasks Tasks to schedule; stored by reference and must outlive this
  /// object.
  /// @note Construct before entering the main loop.
  constexpr I2cBus(I2C_HandleTypeDef* hi2c, Tasks&... tasks)
      : hi2c_(hi2c), tasks_(tasks...) {}

  I2cBus(const I2cBus&) = delete;
  I2cBus& operator=(const I2cBus&) = delete;

  /// @brief Main loop entry: finishes the active transfer, starts the next
  /// pending task, and recovers the bus after a failure.
  /// @note Call only from main loop context.
  void Poll() noexcept {
    {
      const InterruptGuard guard;
      PollFromIsr();
    }
    if (active_ == kNeedsRecovery) Recover();
  }

  /// @brief Continues the transfer chain: finishes the active transfer and
  /// starts the next pending task.
  /// @note Call from HAL_I2C_MasterTxCpltCallback() or
  /// HAL_I2C_MasterRxCpltCallback(); see I2cBus for the concurrency limits.
  void PollFromIsr() noexcept {
    if (active_ == kNeedsRecovery) return;  // Main loop recovers the bus first.
    if (active_ != kNoActiveTask) {
      // Active transfers present.
      if (hi2c_->State == HAL_I2C_STATE_READY) {
        // Current task complete; bus idle.
        FinishAt(active_, hi2c_->ErrorCode == HAL_I2C_ERROR_NONE);
      } else if (timeout_checker_.IsTimedOut()) {
        // Transmission timed out.
        FinishAt(active_, false);
      }
    }
    // Deliberate fall-through: a finished transfer frees the bus, so the next
    // pending task starts in the same call.
    if (active_ == kNoActiveTask) StartNext();
  }

  /// @brief Returns true when the bus is idle.
  [[nodiscard]] bool idle() const noexcept { return active_ == kNoActiveTask; }

 private:
  using TaskState = internal_i2c::I2cTaskState;

  // I2C bus timeout: 50 ms (~2.2 kB max payload at 400 kHz, 9 bits/byte).
  static constexpr uint32_t kTimeoutMs = 50;

  // No active task.
  static constexpr uint8_t kNoActiveTask = 0xFF;
  // Transfer failed; the bus needs recovery by the main loop.
  static constexpr uint8_t kNeedsRecovery = 0xFE;

  // Starts the highest-priority pending task; false if none started.
  template <uint8_t kIndex = 0>
  bool StartNext() noexcept {
    if constexpr (kIndex == sizeof...(Tasks)) {
      return false;
    } else {
      auto& task = etl::get<kIndex>(tasks_);
      if (task.state_ != TaskState::kPending) return StartNext<kIndex + 1>();
      if (task.Start(hi2c_) != HAL_OK) {
        // Cannot start: the bus needs recovery before anything else runs.
        task.state_ = TaskState::kFault;
        active_ = kNeedsRecovery;
        task.Notify();
        return false;
      }
      active_ = kIndex;
      timeout_checker_.Reset();  // Reset the timeout timer.
      return true;
    }
  }

  // Finishes the task at `index`: updates its state and notifies it.
  template <uint8_t kIndex = 0>
  void FinishAt(uint8_t index, bool ok) noexcept {
    if constexpr (kIndex < sizeof...(Tasks)) {
      if (index != kIndex) {
        FinishAt<kIndex + 1>(index, ok);
        return;
      }
      auto& task = etl::get<kIndex>(tasks_);
      task.state_ = ok ? TaskState::kIdle : TaskState::kFault;
      active_ = ok ? kNoActiveTask : kNeedsRecovery;
      task.Notify();
    }
  }

  // Repairs the bus after a failure.
  [[gnu::noinline]] void Recover() noexcept {
    HAL_I2C_DeInit(hi2c_);
    internal_i2c::I2cBusClear(hi2c_->Instance);
    HAL_I2C_Init(hi2c_);
    active_ = kNoActiveTask;
  }

  // I2C peripheral handle.
  I2C_HandleTypeDef* hi2c_;
  // Registered tasks, stored by reference; highest to lowest priority.
  etl::tuple<Tasks&...> tasks_;
  // Active task index, or kNoActiveTask, or kNeedsRecovery.
  uint8_t active_ = kNoActiveTask;
  // Tracks transfer timeout.
  TimeoutChecker<HAL_GetTick, kTimeoutMs> timeout_checker_;
};

}  // namespace app

#endif
