#ifndef APP_MUSIC_PLAYER_HPP_
#define APP_MUSIC_PLAYER_HPP_

#include <cstdint>

#include "etl/array.h"
#include "etl/type_traits.h"
#include "serial_tick.hpp"

namespace app {

/// @brief Plays a midi2hpp melody on a buzzer through `Pwm`.
///
/// Main-loop only.
/// @tparam kNowFn Time base; `tick_length` uses its units.
/// @tparam kPwmTickHz PWM timer clock after its prescaler.
/// @tparam PwmType PWM output. Contract: only the player may operate it while
/// running (Start() to Pause()/Stop()); while stopped (after Pause()/Stop(),
/// before the next Start()), the player does not operate it; it must be off
/// when Start() begins playback.
/// @note Poll() must run at least once per half tick range; each note must be
/// shorter than that.
template <auto kNowFn, uint32_t kPwmTickHz, typename PwmType>
class MusicPlayer {
 public:
  using Tick = etl::decay_t<decltype(kNowFn())>;
  static_assert(etl::is_unsigned_v<Tick>, "kNowFn must return unsigned ticks");

  constexpr MusicPlayer() = default;
  MusicPlayer(const MusicPlayer&) = delete;
  MusicPlayer& operator=(const MusicPlayer&) = delete;

  /// @brief Selects the melody to play.
  /// @tparam Melody midi2hpp melody class.
  /// @param tick_length Melody tick in `kNowFn` units.
  template <typename Melody>
  void Configure(Tick tick_length) noexcept {
    note_count_ = Melody::kNoteCount;
    read_note_ = &ReadNote<Melody>;
    tick_length_ = tick_length;
    Stop();
  }

  /// @brief Starts or resumes playback.
  void Start() noexcept {
    if (state_.playback == Playback::kRunning) return;
    // Refuse to play if not configured or if the melody is empty.
    if (note_count_ == 0) return;
    const Tick now = kNowFn();
    // Set `note_time_` to the note end tick.
    note_time_ = SerialTick<Tick>::Deadline(now, note_time_);

    state_.playback = Playback::kRunning;
    Play(note_index_);
  }

  /// @brief Pauses playback.
  void Pause() noexcept {
    if (state_.playback != Playback::kRunning) return;
    const Tick now = kNowFn();
    if (SerialTick<Tick>::HasReached(now, note_time_)) {
      note_time_ = 0;  // Current note has ended. Set `note_time_` to 0.
    } else {
      // Current note has not ended. Set `note_time` to remaining ticks.
      note_time_ = SerialTick<Tick>::Elapsed(note_time_, now);
    }

    state_.playback = Playback::kStopped;
    StopPwm();
  }

  /// @brief Stops playback and rewinds to the first note.
  void Stop() noexcept {
    state_.playback = Playback::kStopped;  // Update status.
    StopPwm();

    Rewind();
  }

  /// @brief Rewinds to the first note.
  void Rewind() noexcept {
    note_index_ = 0;
    switch (state_.playback) {
      case (Playback::kStopped):
        // Reset `note_time_` if melody configured and non-empty; else zero.
        note_time_ = note_count_ == 0 ? 0 : NoteDuration(0);
        break;
      case (Playback::kRunning):
        // Set `note_time_` to the first note's end time and play it.
        note_time_ = SerialTick<Tick>::Deadline(kNowFn(), NoteDuration(0));
        Play(0);
        break;
    }
  }

  /// @brief Advances playback.
  void Poll() noexcept {
    if (state_.playback != Playback::kRunning) return;
    const Tick now = kNowFn();
    if (!SerialTick<Tick>::HasReached(now, note_time_)) return;
    /// @brief How much shorter the next note should play.
    /// @details Initialized to ticks the current note overran.
    Tick late = SerialTick<Tick>::Elapsed(now, note_time_);
    while (++note_index_ < note_count_) {
      const Tick duration = NoteDuration(note_index_);
      if (duration > late) {  // Timely, adjust the duration and play this note.
        note_time_ = SerialTick<Tick>::Deadline(now, duration - late);
        Play(note_index_);
        break;
      }
      late -= duration;  // Too late, skip this note.
    }
    if (note_index_ == note_count_) Stop();  // End reached; stops playback.
  }

  /// @brief Returns true while playback is running.
  [[nodiscard]] bool IsPlaying() const noexcept {
    return state_.playback == Playback::kRunning;
  }

 private:
  enum class Playback : uint8_t { kStopped, kRunning };

  struct State {
    Playback playback : 1 = Playback::kStopped;  ///< Current playback status.
    bool output_on : 1 = false;                  ///< True while PWM is running.
  };
  static_assert(sizeof(State) == 1);

  struct Note {
    Tick duration;  ///< Melody ticks.
    int8_t pitch;
  };

  using ReadNoteFn = Note (*)(size_t);

  /// @brief C6–B6 periods in PWM ticks; other octaves are shifted.
  static constexpr auto kPeriods = [] {
    /// @brief C6–B6 frequencies in Hz.
    constexpr etl::array<double, 12> kFrequenciesHz = {
        0x1.05a0250c2b956p+10, 0x1.152ec0e758e6fp+10, 0x1.25aa2e3af0b21p+10,
        0x1.3720820155764p+10, 0x1.49a0a791e127bp+10, 0x1.5d3a6d600cabcp+10,
        0x1.71fe927ca0de9p+10, 0x1.87fed4e47adffp+10, 0x1.9f4e00a91d08ep+10,
        0x1.b800000000000p+10, 0x1.d229ec465c8a2p+10, 0x1.ede22007f7918p+10};
    etl::array<uint16_t, 12> periods{};
    for (size_t i = 0; i < periods.size(); ++i) {
      periods[i] = static_cast<uint16_t>(kPwmTickHz / kFrequenciesHz[i] + 0.5);
    }
    return periods;
  }();

  template <typename Melody>
  static Note ReadNote(size_t index) noexcept {
    const auto& note = Melody::kNotes[index];
    return {static_cast<Tick>(note.duration_tick), note.pitch};
  }

  /// @brief Returns note `index` duration in `kNowFn` ticks.
  [[nodiscard]] Tick NoteDuration(size_t index) const noexcept {
    return tick_length_ * read_note_(index).duration;
  }

  /// @brief Converts a MIDI pitch to a 50% duty PWM period.
  /// @param pitch MIDI pitch, not rest.
  /// @note Out-of-range pitches are clamped.
  [[nodiscard]] static typename PwmType::Config ConfigForPitch(
      int8_t pitch) noexcept {
    const uint32_t pitch_u32 = static_cast<uint32_t>(pitch);
    const uint32_t octave = pitch_u32 / 12;
    const uint32_t semitone = pitch_u32 - octave * 12;
    uint32_t period = kPeriods[semitone];
    const int shift = static_cast<int>(octave) - 7;
    if (shift > 0) {
      period = (period + (1u << (shift - 1))) >> shift;  // Rounded right shift.
    } else if (shift < 0) {
      period <<= -shift;
    }
    period = etl::clamp<uint32_t>(period, 2, 0x10000);
    return {static_cast<uint16_t>(period - 1),
            static_cast<uint16_t>(period / 2)};
  }

  /// @brief Applies note `index` to PWM.
  void Play(size_t index) noexcept {
    const Note note = read_note_(index);
    if (note.pitch < 0) {
      StopPwm();
    } else {
      StartPwm();
      PwmType::Apply(ConfigForPitch(note.pitch));
    }
  }

  /// @brief Starts PWM output.
  /// @note Idempotent: repeated calls are no-ops.
  void StartPwm() noexcept {
    if (state_.output_on == true) return;
    PwmType::Start();
    state_.output_on = true;
  }

  /// @brief Stops PWM output.
  /// @note Idempotent: repeated calls are no-ops.
  void StopPwm() noexcept {
    if (state_.output_on == false) return;
    PwmType::Stop();
    state_.output_on = false;
  }

  ReadNoteFn read_note_ = nullptr;
  size_t note_count_ = 0;  ///< Number of notes; cannot be 0 while playing.
  size_t note_index_ = 0;  ///< Note playing.
  Tick tick_length_ = 0;   ///< Melody tick in `kNowFn` tick.
  Tick note_time_ = 0;  ///< Note end while playing; ticks left while stopped.
  State state_ = {};
};

}  // namespace app

#endif
