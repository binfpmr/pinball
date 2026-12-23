# Pinball

A one-screen pinball prototype in C++20 with [raylib](https://www.raylib.com).

## Build and run

Needs a C++ compiler, CMake 3.24+ and, for the first build, a network
connection: CMake downloads a prebuilt raylib 6.2 (Linux x86-64) into `build/`.

    cmake -B build
    cmake --build build -j4
    ./build/pinball

`./build/pinball --demo` lets the computer play.

## Controls

| Key                | Action                                             |
|--------------------|----------------------------------------------------|
| Left / A           | left flipper                                       |
| Right / D          | right flipper                                      |
| Space / Down       | hold to pull the spring, release to shoot; restart |
| Esc                | quit                                               |

## Scoring

Bumper 100, slingshot 10, target 500 (50 if already lit), all six targets 5000.
Three balls per game.

## Code

- `src/game.*`: rules, table layout and physics, without raylib. The tuning
  constants are at the top of `game.hpp`.
- `src/main.cpp`: window, input, drawing.
- `src/sounds.*`: sound effects, synthesised at start-up.
- `tests/sim_test.cpp`: a bot plays 200 games. Run `ctest --test-dir build -j4`.
