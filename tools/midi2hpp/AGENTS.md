# AGENTS.md

## midi2hpp.py

midi2hpp.py is a tool that extracts the melody from a MIDI file (Standard MIDI File, SMF) into a C++ header file used for buzzer playback.

The program extracts `(duration_tick, pitch)` in order, meaning that for the next `duration_tick` ticks, the buzzer pitch must be set to `pitch`. The user must explicitly specify the relationship between ticks and time (a positive real ratio) and the data type used to store ticks; the tool must check for data overflow. `pitch` is recorded as a MIDI Note Number; in particular, `-1` is a rest.

The user must specify the song name.

Process the song name to form an identifier (song ID): first convert uppercase letters to lowercase; then keep only letters (`'A'-'Z'`, `'a'-'z'`) and digits (`'0'-'9'`), replacing each contiguous run of other characters with a single underscore (`'_'`), then remove trailing underscores; finally append an underscore followed by the first 8 characters of the lowercase hexadecimal SHA-1 hash of the original name.

Process the identifier (song ID) to form the class name: split on underscores, convert to PascalCase, and prepend "Midi".

Process the identifier (song ID) to form the include guard: convert to uppercase, prepend "MIDI_", and append "_HPP_".

The user must specify the input MIDI file and output header file paths. The tool must first check that the MIDI file has only one piano track. If a file already exists at the output file path, or if the file does not exist but its directory exists, overwrite or create it; if the output file path points to an existing directory, write a file with the default name into that directory. The default filename is `midi_<NAME>_<HASH>.hpp`, where `<NAME>` is the lowercase song name and `<HASH>` is the lowercase hash. The program is not allowed to create directories.

Note that a project may need to convert multiple melodies. They are each in a separate header file and are compiled together.

Before starting maintenance, you must confirm the following without exception:
1. If only the working directory is writable and the machine has no module, check: is uv or a similar tool installed locally? If not, ask the user to install it.
2. Is there a sample MIDI file for debugging? If one is needed but missing, ask the user to provide it.

Maintenance notes:
1. Keep the code as simple as possible. The tool is only used by this project, so write it as simply as possible; there is no need to focus on extensibility.
2. Add simple English comments.
3. If package downloads are slow, ask the user for a proxy or mirror.
4. The output may be compiled by the parent project, so minimize Flash usage as much as possible.
5. The output headers must follow the [Google C++ Style Guide](https://google.github.io/styleguide/cppguide.html).
6. Before delivery, format with the black formatter.

## README.md

Only specify the tool's behavior and input/output methods; no need to explain implementation details, the tool's purpose, or similar content.

## Work

If you do not have write permission for the target file, write the result in the working directory and provide the file path when submitting; do not copy it directly into the chat.

Unless directly requested by the user, do not make any changes to git or remotes in any form.
