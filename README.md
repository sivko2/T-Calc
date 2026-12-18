# T-Calc

T-Calc is a full screen standard calculator for the Linux terminal, written in C++.

It runs on any Linux system, with Debian as the primary target. It has no external
library dependencies: the terminal is driven directly with ANSI escape sequences.

## Features

- Uses its own (alternate) screen; the original terminal content is restored on exit
- Border around the screen, adapts to terminal resizing
- Keyboard and mouse support
- Operations: `+`, `-`, `*`, `/`, `CE`, `C`, `0-9`, `=`, `.`, `+/-`, `x²`, `√x`, `1/x`,
  `(`, `)`, `%` and Backspace
- About (F8) and Help (F9) dialogs, direct exit with F10

## Requirements

- Linux
- C++17 compiler (`g++` or `clang++`)
- GNU `make`

On Debian / Ubuntu:

```sh
sudo apt install build-essential
```

## Building

```sh
make            # Build build/tcalc
make run        # Build and run
make clean      # Remove build output
sudo make install          # Install to /usr/local/bin/tcalc
make install PREFIX=~/.local   # Install to a custom prefix
```

The executable is created as `build/tcalc`.

## Versioning

The version has the format `v<MAJOR>.<MINOR>-b<BUILD>`, for example `v0.1-b5`.

- `MAJOR` and `MINOR` are defined in `src/version.hpp`
- `BUILD` is increased automatically on each build and stored in `build/build_number`
  (`make clean` keeps the build number)

## Usage

```sh
./build/tcalc
```

### Keyboard

| Key              | Action                          |
|------------------|---------------------------------|
| `0`-`9`, `.`     | Digits and decimal point        |
| `+` `-` `*` `/`  | Add, subtract, multiply, divide |
| `(` `)`          | Parentheses                     |
| `Enter` or `=`   | Calculate result                |
| `%`              | Percent                         |
| `N`              | Change sign (+/-)               |
| `Q`              | Square (x²)                     |
| `S`              | Square root (√x)                |
| `R`              | Reciprocal (1/x)                |
| `Backspace`      | Delete last digit               |
| `Delete` or `E`  | Clear entry (CE)                |
| `Esc` or `C`     | Clear all (C)                   |
| `F8`             | About                           |
| `F9`             | Help                            |
| `F10`            | Exit                            |

### Mouse

Click the calculator buttons and the shortcut labels on the bottom border.

## Project Structure

```
src/
  main.cpp          Entry point
  app.cpp/.hpp      Application, layout, input handling and dialogs
  calculator.cpp/.hpp   Calculator engine (expressions, operators, functions)
  screen.cpp/.hpp   Off-screen buffer and rendering
  terminal.cpp/.hpp Raw terminal mode, keyboard and mouse input
  version.cpp/.hpp  Version information
build/              Build output (object files, executable, build number)
Makefile
```

## License

Licensed under the Apache License, Version 2.0. See [LICENSE](LICENSE).

Copyright © Pronic Apps, Roman Verhocvsek s.p.
