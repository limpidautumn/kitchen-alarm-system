# midi2hpp

Converts a single-piano-track MIDI file to a C++ header file for buzzer playback.

- Input: one piano track only; for polyphony, keep only the highest note.
- Output: a C++17 header file with `kNotes[]`, where each entry is `{duration_tick, pitch}`. `pitch` is the MIDI note number; `-1` is a rest. `duration_tick` is rounded and at least 1; adjacent identical pitches are merged, and gaps shorter than 5 ms are merged into the preceding note. Each song gets its own class.
- Parameters: `x` is the duration of one tick in seconds; `t` is the tick type, one of `uint8_t` / `uint16_t` / `uint32_t` / `uint64_t`.

Usage:
```bash
midi2hpp.py in.mid out.hpp -n TruE -x 0.013 -t uint8_t
midi2hpp.py  # interactive input
```
