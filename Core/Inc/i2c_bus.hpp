#ifndef APP_I2C_BUS_HPP
#define APP_I2C_BUS_HPP

#include <cstdint>

#include "etl/tuple.h"
#include "etl/type_traits.h"
#include "etl/utility.h"
#include "stm32f0xx_hal.h"
#include "timeout_checker.hpp"

namespace app {

/// @brief Short busy-wait delay for bit-banged I2C timing.
/// @note Approximately 6 us at 48 MHz; exact timing is not critical.
inline void I2cBusDelay() noexcept {
  for (volatile int i = 0; i < 50; ++i) __NOP();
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

template <typename... Tasks>
class I2cBus;

/// @brief Base state for an I2C DMA task managed by I2cBus.
/// @note All public methods must be called only from main loop context.
class I2cTaskBase {
 public:
  /// @brief Task lifecycle state.
  enum class State : uint8_t {
    kIdle,     ///< Idle, or completed successfully.
    kPending,  ///< Waiting to send, or transmitting.
    kFault,    ///< Transfer error.
  };

  /// @brief Marks this task pending if it is not already pending.
  /// @return true if accepted; false if the task is already pending.
  /// @note Call only from main loop context.
  bool Submit() noexcept {
    if (state_ == State::kPending) return false;
    state_ = State::kPending;
    return true;
  }

  /// @brief Returns the current task state.
  /// @note Call only from main loop context.
  [[nodiscard]] State state() const noexcept { return state_; }

 protected:
  template <typename... Tasks>
  friend class I2cBus;

  // Current task state.
  State state_ = State::kIdle;
  // 7-bit I2C address of the target device, left-shifted by one
  uint8_t address_ = 0;
};

/// @brief DMA transmit task.
/// @note All public methods must be called only from main loop context.
class I2cTaskXmit : public I2cTaskBase {
 public:
  /// @brief Configures the data-transmit task.
  /// @param address I2C address of the target device.
  /// @param data Pointer to the buffer holding the data to be sent. The caller
  /// must keep it valid while `state_` is `State::kPending`.
  /// @param data_size Size of the data buffer, in bytes.
  /// @note Main loop only. Configure before Submit(). Ignored while pending.
  void Configure(uint8_t address, uint8_t* data, uint16_t data_size) noexcept {
    if (state_ == State::kPending) return;
    address_ = address;
    data_ = data;
    data_size_ = data_size;
  }

 private:
  template <typename... Tasks>
  friend class I2cBus;

  // Performs the task's actual operation; called by I2cBus.
  HAL_StatusTypeDef Start(I2C_HandleTypeDef* hi2c) noexcept {
    return HAL_I2C_Master_Transmit_DMA(hi2c, address_, data_, data_size_);
  }

  // Storage for data to be sent; owned by the task initiator and must remain
  // valid while `state_` is `State::kPending`.
  uint8_t* data_ = nullptr;
  // Length in bytes of the buffer pointed to by data_.
  uint16_t data_size_ = 0;
};

/// @brief DMA receive task.
/// @note All public methods must be called only from main loop context.
class I2cTaskRecv : public I2cTaskBase {
 public:
  /// @brief Configures the data-receive task.
  /// @param address I2C address of the target device.
  /// @param data Pointer to the buffer holding the data to be received. The
  /// caller must keep it valid while `state_` is `State::kPending`.
  /// @param data_size Size of the data buffer, in bytes.
  /// @note Main loop only. Configure before Submit(). Ignored while pending.
  void Configure(uint8_t address, uint8_t* data, uint16_t data_size) noexcept {
    if (state_ == State::kPending) return;
    address_ = address;
    data_ = data;
    data_size_ = data_size;
  }

 private:
  template <typename... Tasks>
  friend class I2cBus;

  // Performs the task's actual operation; called by I2cBus.
  HAL_StatusTypeDef Start(I2C_HandleTypeDef* hi2c) noexcept {
    return HAL_I2C_Master_Receive_DMA(hi2c, address_, data_, data_size_);
  }

  // Storage for data to be received; owned by the task initiator and must
  // remain valid while `state_` is `State::kPending`.
  uint8_t* data_ = nullptr;
  // Length in bytes of the buffer pointed to by data_.
  uint16_t data_size_ = 0;
};

/// @brief Cooperative, single-context I2C DMA task scheduler.
/// @tparam Tasks Task types derived from I2cTaskBase; tuple order is priority.
/// @note All public methods must be accessed only from main loop context.
template <typename... Tasks>
class I2cBus {
 public:
  static_assert(sizeof...(Tasks) > 0, "at least one task is required");
  static_assert((etl::is_base_of_v<I2cTaskBase, Tasks> && ...),
                "all tasks must derive from app::I2cTaskBase");

  /// @brief Constructs a bus around an STM32 I2C handle and registered tasks.
  /// @param hi2c HAL I2C handle; must outlive this object.
  /// @param tasks Tasks to schedule; stored by reference and must outlive this
  /// object.
  /// @note Construct before entering the main loop; access only from the main
  /// loop context afterwards.
  I2cBus(I2C_HandleTypeDef* hi2c, Tasks&... tasks)
      : hi2c_(hi2c), tasks_(tasks...) {}

  I2cBus(const I2cBus&) = delete;
  I2cBus& operator=(const I2cBus&) = delete;

  /// @brief Advances the bus state machine: completes the active DMA transfer,
  /// then starts the next pending task if the bus becomes idle.
  /// @note Call only from main loop context. Do not call from ISR.
  void Poll() {
    if (active_ != nullptr) {
      // Active transfers present.
      if (hi2c_->State == HAL_I2C_STATE_READY) {
        // Current task complete; bus idle.
        Finish(hi2c_->ErrorCode == HAL_I2C_ERROR_NONE);
      } else if (timeout_checker_.IsTimedOut()) {
        // Transmission timed out.
        Finish(false);
      }
    }
    // Deliberate fall-through: Finish() can clear active_, allowing the next
    // transfer to start in the same Poll().
    if (active_ == nullptr) {
      // No active transfers.
      StartNext();
    }
  }

  /// @brief Returns true when no task is active.
  [[nodiscard]] bool idle() const noexcept { return active_ == nullptr; }

 private:
  // I2C bus timeout: 50 ms (~2.2 kB max payload at 400 kHz, 9 bits/byte).
  static constexpr uint32_t kTimeoutMs = 50;

  bool StartNext() noexcept {
    return etl::apply(
        [this](auto&... tasks) { return (StartFrom(tasks) || ...); }, tasks_);
  }

  template <typename Task>
  bool StartFrom(Task& task) noexcept {
    if (task.state_ != Task::State::kPending) return false;

    if (task.Start(hi2c_) == HAL_OK) {
      active_ = &task;
      timeout_checker_.Reset();  // Reset the timeout timer.
      return true;
    }

    task.state_ = Task::State::kFault;
    Restart();
    return false;
  }

  void Finish(bool ok) noexcept {
    active_->state_ =
        ok ? I2cTaskBase::State::kIdle : I2cTaskBase::State::kFault;
    active_ = nullptr;
    if (!ok) Restart();
  }

  [[gnu::noinline]] void Restart() noexcept {
    HAL_I2C_DeInit(hi2c_);
    I2cBusClear(hi2c_->Instance);
    HAL_I2C_Init(hi2c_);
  }

  // I2C peripheral handle.
  I2C_HandleTypeDef* hi2c_;
  // Registered tasks, stored by reference; highest to lowest priority.
  etl::tuple<Tasks&...> tasks_;
  // Task currently transmitting; nullptr if idle.
  I2cTaskBase* active_ = nullptr;
  // Tracks transfer timeout.
  TimeoutChecker<HAL_GetTick, kTimeoutMs> timeout_checker_;
};

}  // namespace app

#endif
