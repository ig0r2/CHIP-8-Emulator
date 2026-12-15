# CHIP-8 Emulator

A simple [CHIP-8](https://en.wikipedia.org/wiki/CHIP-8) interpreter written in C++ with [SDL3](https://github.com/libsdl-org/SDL).

## Features

- Full standard CHIP-8 instruction set, 64×32 display
- Runs at 700 instructions per second, with 60 Hz display refresh and delay/sound timers
- ROM browser with folder navigation
- 440 Hz beeper for sound
- Resizable window

## Download

Prebuilt binaries for Windows (`.zip`) and Linux (`.tar.gz`) are on the [Releases](https://github.com/ig0r2/CHIP-8-Emulator/releases) page. Extract the archive and run `chip8.exe` on Windows or `./chip8` on Linux. The `roms` folder is included.

## Building

Requirements:

- CMake 3.24+
- A C++20 compiler (MSVC, Clang or GCC)
- Git (CMake downloads and builds SDL3 automatically via `FetchContent`)

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

The executable is written to `build/bin/`, and the `roms` folder is copied next to it after each build.

## Usage

Run `chip8` and pick a ROM from the menu. ROMs are loaded from the `roms` folder next to the executable.

### Menu controls

| Key                      | Action                         |
|--------------------------|--------------------------------|
| ↑ / ↓                    | Move selection                 |
| Enter / →                | Open folder or start ROM       |
| Esc / ←                  | Go up one folder (quit at top) |

### In-game controls

The CHIP-8 hex keypad is mapped to the left side of a QWERTY keyboard:

```
CHIP-8 keypad        Keyboard
┌───┬───┬───┬───┐    ┌───┬───┬───┬───┐
│ 1 │ 2 │ 3 │ C │    │ 1 │ 2 │ 3 │ 4 │
├───┼───┼───┼───┤    ├───┼───┼───┼───┤
│ 4 │ 5 │ 6 │ D │    │ Q │ W │ E │ R │
├───┼───┼───┼───┤    ├───┼───┼───┼───┤
│ 7 │ 8 │ 9 │ E │    │ A │ S │ D │ F │
├───┼───┼───┼───┤    ├───┼───┼───┼───┤
│ A │ 0 │ B │ F │    │ Z │ X │ C │ V │
└───┴───┴───┴───┘    └───┴───┴───┴───┘
```

Press **Esc** to leave the game and return to the ROM browser.

## Included ROMs

The `Games`, `Demos` and `Programs` folders come from the [dmatlack/chip8](https://github.com/dmatlack/chip8/tree/master/roms) repository. That repository redistributes the *Chip-8 Program Pack* by Revival Studios, a collection of CHIP-8 programs gathered from around the web. The pack may be freely distributed in its original form. Original authors are credited in the file names, and many ROMs have a `.txt` file with instructions.

`roms/Testing` contains test ROMs from [Timendus' CHIP-8 test suite](https://github.com/Timendus/chip8-test-suite) (CHIP-8 logo, IBM logo, Corax+, flags, quirks, keypad, beep), used to check the emulator's correctness.

| Folder              | Contents |
|---------------------|----------|
| `roms/Games`        | Games |
| `roms/Demos`        | Graphical demos |
| `roms/Programs`     | Utilities, pictures and simple test programs |
| `roms/Testing`      | Emulator test ROMs, see below |

All ROMs belong to their respective authors.

## References

- [CHIP-8 on Wikipedia](https://en.wikipedia.org/wiki/CHIP-8)
- [Tobias V. Langhoff - Guide to making a CHIP-8 emulator](https://tobiasvl.github.io/blog/write-a-chip-8-emulator/)
- [Timendus' CHIP-8 test suite](https://github.com/Timendus/chip8-test-suite)
