# Pinball

A scrolling pinball prototype in C++20 with [raylib](https://www.raylib.com).

## Build and run

You need a C++20 compiler and CMake 3.24 or newer. There is no library to
install: on the first build CMake downloads a prebuilt raylib 6.2 into the build
directory, so that build needs a network connection. Only 64-bit x64 is set up.

### Windows

Install [Visual Studio](https://visualstudio.microsoft.com) 2022 or newer with
the workload **Desktop development with C++** (it includes CMake). Then use any
of these:

- **Visual Studio**: *File > Open > Folder*, pick this folder and wait until
  CMake has finished. Choose `pinball.exe` as the startup item and press F5.
- **VS Code**: open this folder and install the two recommended extensions. The
  compiler still comes from Visual Studio, or from the smaller *Build Tools for
  Visual Studio*. Run *CMake: Select a Kit* and pick the one ending in `amd64`,
  then *CMake: Build* and *CMake: Run Without Debugging*.
- **Command line**, in the *x64 Native Tools Command Prompt*:

      cmake -B build
      cmake --build build --config Release
      build\Release\pinball.exe

  This also creates a Visual Studio solution in `build`.

The program is a single `pinball.exe`. On another computer it needs the
Microsoft Visual C++ Redistributable (x64), which most already have.

### Linux

    cmake -B build
    cmake --build build -j4
    ./build/pinball

### Options

`--fullscreen` starts in full screen, `--demo` lets the computer play.

## Controls

| Action                   | Keyboard  | Xbox gamepad               |
|--------------------------|-----------|----------------------------|
| Left flippers            | Left, A   | LB, LT, D-pad left         |
| Right flippers           | Right, D  | RB, RT, B, D-pad right     |
| Shoot, or both flippers  | Space     | A                          |
| Spring only              | Down      | D-pad down                 |
| Show the whole table     | Tab       | Y                          |
| New game                 | R         | Menu                       |
| Full screen on and off   | F, F11    | View                       |
| Quit                     | Esc       |                            |

Hold Space or A to pull the spring while the ball is on it, and release to
shoot. Once the ball is in play, the same button moves all flippers. A gamepad
can be plugged in at any time.

The table is three screens high and the view follows the ball. The ball cannot
drain, so a game lasts until you press R.

## Scoring

| Item                          | Points                      |
|-------------------------------|-----------------------------|
| Bumper / slingshot            | 100 / 10                    |
| Target                        | 500 (50 if already lit)     |
| All ten targets               | 10000                       |
| Hole                          | 500 to 2000, smaller = more |
| Waking the frogs              | 100                         |
| Eaten by a frog               | 400                         |
| Ramp or rail, all the way     | 750 to 1500                 |

A gold hole returns the ball to the spring; a violet one shoots it out of
another hole. The wall above each hole keeps falling balls out, so aim from
below or from the side. A ball that is too fast skips over holes. Enter ramps at the
yellow arrow; a ball that is too slow rolls back.

Six frogs and toads sleep on the table. A slow ball passes through them. A hard,
head-on hit bounces off and wakes them all for 10 seconds. While awake, they catch a ball
that comes close to their mouths, unless it is very fast. It comes out of a
random hole or ramp, and the frog that ate it goes back to sleep.

## Code

- `src/game.*`: rules, table layout and physics, without raylib. The tuning
  constants are at the top of `game.hpp`.
- `src/main.cpp`: window, input, drawing.
- `src/art.*`: drawings of the unicorns, owls and frogs.
- `src/controls.*`: keyboard and gamepad.
- `src/fullscreen.*`: switching full screen on and off.
- `src/sounds.*`: sound effects, synthesised at start-up.
- `tests/sim_test.cpp`: a bot plays 200 games. Run
  `ctest --test-dir build -j4`, on Windows with `-C Release` added.
