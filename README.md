# Pinball

A scrolling pinball prototype in C++20 with [raylib](https://www.raylib.com).

## Build and run

Needs a C++ compiler, CMake 3.24+ and, for the first build, a network
connection: CMake downloads a prebuilt raylib 6.2 (Linux x86-64) into `build/`.

    cmake -B build
    cmake --build build -j4
    ./build/pinball

`./build/pinball --demo` lets the computer play;
`./build/pinball --fullscreen` starts in full screen.

## Controls

| Key                | Action                                    |
|--------------------|-------------------------------------------|
| Left / A           | left flippers                             |
| Right / D          | right flippers                            |
| Space              | ball on the spring: hold to pull, release to shoot; otherwise: all flippers |
| Down               | spring only                               |
| F / F11            | full screen on and off                    |
| Tab (hold)         | show the whole table                      |
| R                  | new game                                  |
| Esc                | quit                                      |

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
- `src/fullscreen.*`: switching full screen on and off.
- `src/sounds.*`: sound effects, synthesised at start-up.
- `tests/sim_test.cpp`: a bot plays 200 games. Run `ctest --test-dir build -j4`.
