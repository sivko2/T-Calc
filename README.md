# T-Calc

T-Calc is a full screen standard and scientific calculator for the Linux terminal, written in C++.

It runs on any Linux system, with Debian as the primary target. It has no external
library dependencies: the terminal is driven directly with ANSI escape sequences.

![T-Clock screenshot](screen.png)

## Features

- Uses its own (alternate) screen; the original terminal content is restored on exit
- Border around the screen, adapts to terminal resizing
- Keyboard and mouse support
- Standard operations: `+`, `-`, `*`, `/`, `CE`, `C`, `0-9`, `=`, `.`, `+/-`, `x²`, `√x`, `1/x`,
  `(`, `)`, `%` and Backspace
- Scientific panel with a **SHIFT** key that gives every scientific key a second function:
  - Trigonometric functions and their inverses: `sin`, `cos`, `tan`, `sin⁻¹`, `cos⁻¹`, `tan⁻¹`
  - Hyperbolic functions and their inverses: `sinh`, `cosh`, `tanh`, `sinh⁻¹`, `cosh⁻¹`, `tanh⁻¹`
  - Angle units: degrees, radians and gradians (`DRG`)
  - Powers and roots: `xʸ`, `ʸ√x`, `x³`, `∛x`
  - Logarithms and exponentials: `log`, `10ˣ`, `ln`, `eˣ`, `log₂`, `2ˣ`
  - `n!` (gamma function for non-integers), `|x|`, `⌊x⌋`, `⌈x⌉`, `mod`
  - Permutations and combinations: `nPr`, `nCr`
  - Constants `π` and `e`, random number `RND`
  - Number entry in exponent form with `EXP` (e.g. `1.5e-3`)
  - Fixed / scientific display notation (`F-E`)
  - Memory: `MS`, `MC`, `MR`, `M+`, `M-`
- Correct operator precedence: `xʸ` / `ʸ√x` (right associative) > `nPr` / `nCr` > `×` / `÷` / `mod` > `+` / `-`
- Status line on the display shows the angle unit, `SHIFT`, memory (`M`) and `F-E`
- Adaptive layout: the scientific panel is shown when the terminal is wide enough (about 60 columns),
  otherwise only the standard keypad is shown (scientific functions stay available from the keyboard)
- About (F8) and scrollable Help (F9) dialogs, direct exit with F10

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

The version has the format `v<MAJOR>.<MINOR>-b<BUILD>`, for example `v0.2-b5`.

- `MAJOR` and `MINOR` are defined in `src/version.hpp`
- `BUILD` is increased automatically on each build and stored in `build/build_number`
  (`make clean` keeps the build number)

## Usage

```sh
./build/tcalc
```

### Keyboard - standard keys

| Key              | Action                          |
|------------------|---------------------------------|
| `0`-`9`, `.` `,` | Digits and decimal point        |
| `+` `-`          | Add, subtract                   |
| `*` or `x`, `/`  | Multiply, divide                |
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

### Keyboard - scientific keys

Each scientific key has two functions. The lower case key runs the first function and the
upper case key runs the second one. You can also press `Tab` (or `Shift+Tab`) to turn on
**SHIFT**: the next key, typed or clicked, then runs its second function, and SHIFT turns off again.

| Key           | First function        | Second function (SHIFT)  |
|---------------|-----------------------|--------------------------|
| `Tab`         | SHIFT on / off        |                          |
| `d` / `D`     | DRG (DEG → RAD → GRAD)| F-E (scientific notation)|
| `z` / `Z`     | MS (memory store)     | MC (memory clear)        |
| `m` / `M`     | M+                    | M-                       |
| `v` / `V`     | MR (memory recall)    | RND (random 0..1)        |
| `p` / `P`     | π                     | e                        |
| `i` / `I`     | sin                   | sin⁻¹                    |
| `o` / `O`     | cos                   | cos⁻¹                    |
| `t` / `T`     | tan                   | tan⁻¹                    |
| `j` / `J`     | sinh                  | sinh⁻¹                   |
| `k` / `K`     | cosh                  | cosh⁻¹                   |
| `u` / `U`     | tanh                  | tanh⁻¹                   |
| `y` `^` / `Y` | xʸ                    | ʸ√x                      |
| `w` / `W`     | x³                    | ∛x                       |
| `f` `!` / `F` | n!                    | \|x\|                    |
| `g` / `G`     | log                   | 10ˣ                      |
| `l` / `L`     | ln                    | eˣ                       |
| `b` / `B`     | log₂                  | 2ˣ                       |
| `a` / `A`     | mod                   | EXP                      |
| `h` / `H`     | nPr                   | nCr                      |
| `[` / `]`     | ⌊x⌋ (floor)           | ⌈x⌉ (ceiling)            |

Examples:

- `2 y 1 0 Enter` → `1024`
- `2 7 Y 3 Enter` → `3` (cube root of 27)
- `9 0 i` → `1` (sin 90° in DEG mode)
- `1 . 5 A 3 n + 1 Enter` → `1.0015` (1.5e-3 + 1)
- `5 H 2 Enter` → `10` (5 choose 2)

### Mouse

Click the calculator buttons and the shortcut labels on the bottom border. When the
terminal is tall enough, the second function of every scientific key is shown above its
first function. The mouse wheel scrolls the Help dialog.

### Calculation rules

- Functions (`x²`, `sin`, `n!`, ...) apply to the shown value, or to the last `( )` group.
- Operator order: `xʸ` `ʸ√x` > `nPr` `nCr` > `×` `÷` `mod` > `+` `-`.
  `xʸ` is right associative: `2 ^ 3 ^ 2 = 2 ^ 9 = 512`.
- Missing `)` are closed automatically by `Enter`.
- `2(3)` and `(2)(3)` multiply implicitly.
- Percent: `200 + 10 % = 220`, `50 × 10 % = 5`.
- `n!` of a non-integer uses the gamma function.
- Memory (`MS` `MR` `M+` `M-` `MC`) is kept when `C` clears all.

### Help dialog

The Help dialog (F9) lists all standard and scientific keys (side by side on wide terminals,
one below the other on narrow ones), followed by how SHIFT works, the calculation rules,
number entry and modes, examples, the status line and mouse usage.

When the Help dialog does not fit on the screen, scroll it with `↑`, `↓`, `PgUp`, `PgDn`,
`Home`, `End` or the mouse wheel. Close it with `Enter`, `Esc`, `Space` or the CLOSE button.

## Project Structure

```
src/
  main.cpp          Entry point
  app.cpp/.hpp      Application, layout, input handling and dialogs
  calculator.cpp/.hpp   Calculator engine (expressions, operators, scientific functions,
                        memory, angle modes)
  screen.cpp/.hpp   Off-screen buffer and rendering
  terminal.cpp/.hpp Raw terminal mode, keyboard and mouse input
  version.cpp/.hpp  Version information
build/              Build output (object files, executable, build number)
Makefile
```

## License

Licensed under the Apache License, Version 2.0. See [LICENSE](LICENSE).

Copyright © Pronic Apps, Roman Verhovsek s.p.
