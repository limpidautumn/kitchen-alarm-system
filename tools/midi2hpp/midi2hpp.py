#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# dependencies = ["mido"]
# ///

"""Convert a single-piano-track MIDI file into a per-song C++17 constexpr note table (pitch -1 = rest)."""

import argparse
import hashlib
import heapq
import math
import re
from collections import defaultdict, deque
from pathlib import Path

import mido

REST = -1
MIN_GAP = 0.005  # shorter note-off gaps are articulation, not rests
TICK_TYPES = {
    "uint8_t": 255,
    "uint16_t": 65535,
    "uint32_t": 4294967295,
    "uint64_t": 18446744073709551615,
}


def positive_float(value):
    number = float(value)
    if not math.isfinite(number) or number <= 0:
        raise ValueError("must be a positive number")
    return number


def tick_type(value):
    value = value.strip().removeprefix("std::")
    if value not in TICK_TYPES:
        raise ValueError("choose uint8_t, uint16_t, uint32_t or uint64_t")
    return value


def ask_path(label):
    while not (value := input(f"{label}: ").strip()):
        print("A path is required.")
    return Path(value).expanduser()


def song_id(name):
    """Build a unique C++ identifier suffix from the song name."""
    slug = re.sub(r"[^a-z0-9]+", "_", name.lower()).strip("_")
    digest = hashlib.sha1(name.encode("utf-8")).hexdigest()[:8]
    return f"{slug}_{digest}" if slug else digest


def song_class(symbol):
    """Build a PascalCase C++ class name from the song ID."""
    words = (word for word in symbol.split("_") if word)
    return "Midi" + "".join(word[0].upper() + word[1:] for word in words)


def format_tick_length(seconds):
    """Express one tick in s, ms or us, choosing the most readable unit."""
    unit, scale = "us", 1e-6
    for candidate, candidate_scale in (("s", 1.0), ("ms", 1e-3), ("us", 1e-6)):
        if seconds >= candidate_scale:
            unit, scale = candidate, candidate_scale
            break
    return f"{seconds / scale:.6f}".rstrip("0").rstrip(".") + f" {unit}"


def ask_song_name():
    while not (value := input("Song name: ").strip()):
        print("A song name is required.")
    return value


def ask_tick_length():
    while True:
        try:
            return positive_float(input("Seconds per tick: "))
        except ValueError:
            print("Enter a positive number.")


def ask_tick_type():
    while True:
        try:
            return tick_type(input("Tick type [uint16_t]: ") or "uint16_t")
        except ValueError as error:
            print(error)


def assert_piano_track(midi):
    """Require exactly one track with notes, using piano program 0."""
    note_tracks = [
        track
        for track in midi.tracks
        if any(message.type == "note_on" and message.velocity > 0 for message in track)
    ]
    assert len(note_tracks) == 1, f"expected one piano track, found {len(note_tracks)}"
    track = note_tracks[0]
    programs = {
        message.program for message in track if message.type == "program_change"
    }
    assert not programs or programs <= {
        0
    }, "only acoustic grand piano (program 0) is supported"
    channels = {
        message.channel
        for message in track
        if message.type == "note_on" and message.velocity > 0
    }
    assert 9 not in channels, "drum channel is not a piano track"


def extract_notes(midi):
    """Return (start_seconds, end_seconds, pitch) tuples."""
    notes = []
    starts = defaultdict(deque)
    now = 0.0
    tempo = 500_000
    # Walk the merged timeline so tempo changes on any track are honored.
    for message in mido.merge_tracks(midi.tracks):
        now += mido.tick2second(message.time, midi.ticks_per_beat, tempo)
        if message.type == "set_tempo":
            tempo = message.tempo
        elif message.type == "note_on" and message.velocity > 0:
            starts[(message.channel, message.note)].append(now)
        elif message.type == "note_off" or (
            message.type == "note_on" and message.velocity == 0
        ):
            queue = starts.get((message.channel, message.note))
            if queue:
                notes.append((queue.popleft(), now, message.note))
    # Close notes left hanging at the end of the file.
    for (_, pitch), queue in starts.items():
        notes.extend((start, now, pitch) for start in queue)
    return notes


def to_mono(notes):
    """Keep only the highest sounding pitch at every point in time."""
    by_start = defaultdict(list)
    times = {0.0}
    for start, end, pitch in notes:
        if end > start:
            by_start[start].append((end, pitch))
            times.update((start, end))
    assert len(times) > 1, "no audible notes found"

    heap = []  # (-pitch, end_time)
    segments = []  # (start, end, pitch)
    times = sorted(times)
    for start, end in zip(times, times[1:]):
        for note_end, pitch in by_start[start]:
            heapq.heappush(heap, (-pitch, note_end))
        while heap and heap[0][1] <= start:
            heapq.heappop(heap)
        pitch = -heap[0][0] if heap else REST
        if segments and segments[-1][2] == pitch:
            segments[-1] = (segments[-1][0], end, pitch)
        else:
            segments.append((start, end, pitch))
    return segments


def quantize(segments, tick_length):
    """Round to ticks (half up), guarantee >=1 tick, merge equal neighbours."""

    def tick(seconds):
        return int(seconds / tick_length + 0.5)

    notes = []
    for start, end, pitch in segments:
        duration = tick(end) - tick(start)
        # Fold tiny gaps into the previous note instead of emitting a 1-tick rest.
        if pitch == REST and end - start < MIN_GAP:
            if notes:
                notes[-1] = (notes[-1][0] + duration, notes[-1][1])
            continue
        duration = max(1, duration)
        if notes and notes[-1][1] == pitch:
            notes[-1] = (notes[-1][0] + duration, pitch)
        else:
            notes.append((duration, pitch))
    return notes


def make_header(notes, tick_type_name, tick_length, source, song_name, symbol):
    # A unique guard and class name let several song headers coexist in one build.
    guard = f"MIDI_{symbol.upper()}_HPP_"
    class_name = song_class(symbol)
    lines = [
        f"#ifndef {guard}",
        f"#define {guard}",
        "",
        f"// Song: {song_name}",
        f"// Generated by midi2hpp from {source.name}; 1 tick = {format_tick_length(tick_length)}.",
        f"// pitch {REST} is a rest.",
        "",
        "#include <stddef.h>",
        "#include <stdint.h>",
        "",
        f"class {class_name} {{",
        " public:",
        f"  using Tick = {tick_type_name};",
        "",
        "  struct Note {",
        "    Tick duration_tick;",
        "    int8_t pitch;",
        "  };",
        "",
        f"  static constexpr int8_t kRest = {REST};",
        "",
        "  static constexpr Note kNotes[] = {",
    ]
    lines += [f"      {{{duration}, {pitch}}}," for duration, pitch in notes]
    lines += [
        "  };",
        "",
        "  static constexpr size_t kNoteCount = sizeof(kNotes) / sizeof(kNotes[0]);",
        "};",
        "",
        f"#endif  // {guard}",
        "",
    ]
    return "\n".join(lines)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("input", nargs="?", type=Path, help="input MIDI file")
    parser.add_argument(
        "output", nargs="?", type=Path, help="output C++ header or directory"
    )
    parser.add_argument(
        "-x", "--tick-length", type=positive_float, help="seconds per tick"
    )
    parser.add_argument("-t", "--tick-type", type=tick_type, help="duration_tick type")
    parser.add_argument(
        "-n", "--song-name", help="song name for class name and default filename"
    )
    args = parser.parse_args()

    source = (args.input or ask_path("Input MIDI file")).expanduser()
    destination = (args.output or ask_path("Output header file")).expanduser()
    assert source.is_file(), f"input is not a file: {source}"

    song_name = (
        args.song_name if args.song_name is not None else ask_song_name()
    ).strip()
    assert song_name, "song name is required"
    symbol = song_id(song_name)

    # An output directory gets a song-specific default filename.
    if destination.is_dir():
        destination /= f"midi_{symbol}.hpp"

    # The output may overwrite a file, but its directory must already exist.
    assert destination.is_file() or (
        not destination.exists() and destination.parent.is_dir()
    ), f"output must be a file or a new file in an existing directory: {destination}"

    tick_length = args.tick_length or ask_tick_length()
    tick_type_name = args.tick_type or ask_tick_type()

    midi = mido.MidiFile(source)
    assert_piano_track(midi)
    notes = quantize(to_mono(extract_notes(midi)), tick_length)
    assert notes, "no notes to write"
    longest = max(duration for duration, _ in notes)
    assert (
        longest <= TICK_TYPES[tick_type_name]
    ), f"duration {longest} does not fit {tick_type_name}"

    destination.write_text(
        make_header(notes, tick_type_name, tick_length, source, song_name, symbol),
        encoding="utf-8",
    )
    print(
        f"Wrote {len(notes)} entries ({sum(d for d, _ in notes)} ticks) to {destination}"
    )


if __name__ == "__main__":
    main()
