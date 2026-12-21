# Parchís AI

An alpha-beta player for a deterministic variant of Parchís, the Spanish version of Parcheesi, written in C++. It beat two of the three reference bots of my Artificial Intelligence course at the University of Granada.

**What is mine:** the search algorithms and the heuristic, in [`src/personal/AIPlayer.cpp`](src/personal/AIPlayer.cpp). The game engine, the interface and the rest of the code come from the course. See [credits](#credits).

## What it does

- Plays complete games on its own, or against a person in the graphical interface.
- Searches up to 7 moves ahead with alpha-beta pruning and move ordering.
- Evaluates positions with a hand-written heuristic: threats, progress, walls, captures and goals.
- Includes four alpha-beta variants to compare: basic, with move ordering, probabilistic, and mixed.

## Demo

My player (yellow and green) against a simple greedy player (blue and red). Pauses have been cut.

![Parchís game between two AI players](docs/demo.gif)

## The game

Each player controls two colors with two pieces each. **There is no luck:** instead of rolling a die, the player chooses a number from the ones still available (1, 2, 4, 5, 6 and a special die), and they refill once all have been used. Capturing a piece gives a 20-square move, and reaching the goal gives a 10-square move.

This makes it a two-player game with perfect information, which is what minimax and alpha-beta are designed for.

## How it works

1. **Search.** Alpha-beta explores the game tree up to a fixed depth, with a limit of 3.5 million nodes per move, and skips the branches that cannot change the result.
2. **Move ordering.** In the first three levels, moves are sorted by their heuristic value before exploring them. Looking at the best moves first produces more cuts, which allows a greater depth.
3. **Evaluation.** At the depth limit, the heuristic scores the position as `my score - 0.6 * rival score`:

| Situation | Points |
|---|---|
| Can land on a lone rival piece on an unsafe square | +8 |
| Distance to the goal | -1 for every 10 squares |
| The piece has just been captured | -12 |
| The piece has just reached the goal | +14 |
| The piece has just bounced off the goal | -10 |
| In the final corridor | +3 |
| At home | -3 |
| Part of a wall outside the final corridor | +3 |

## Design decisions

- **Move ordering only near the root.** Sorting requires evaluating every child, so it is done only where a cut saves the most work.
- **The rival counts for less (0.6).** This makes the player favor its own progress over blocking the rival.
- **Probabilistic pruning.** This variant cuts when `beta - alpha < epsilon`, before the bounds cross. It explores less, but may miss the best move.
- **Weights set by trial and error** against the course bots, not learned.

## Results

Games against the three course bots ("ninjas"), playing first (P1) and second (P2). ✅ win, ❌ loss.

| Algorithm | Depth | Ninja 1 (P1 / P2) | Ninja 2 (P1 / P2) | Ninja 3 (P1 / P2) |
|---|---|---|---|---|
| Alpha-beta | 6 | ❌ / ❌ | ❌ / ✅ | ❌ / ❌ |
| **With move ordering** | 7 | ✅ / ✅ | ✅ / ✅ | ❌ / ❌ |
| Probabilistic (epsilon 1) | 6 | ❌ / ❌ | ❌ / ❌ | ❌ / ❌ |
| Mixed (epsilon 0.5) | 7 | ✅ / ✅ | ✅ / ✅ | ❌ / ❌ |

These results are from May 2025. The bots ran on a university server that is no longer available, so they cannot be repeated.

## How to run it

Tested on Ubuntu 24.04 with SFML 2.6.

```bash
sudo apt install build-essential cmake libsfml-dev
git clone https://github.com/roberto20961/parchis-ai.git
cd parchis-ai
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build

./build/ParchisGame --p1 AI 1 Mine --p2 AI 2 Greedy    # two AI players
./build/ParchisGame --p1 GUI 0 You --p2 AI 1 Mine      # play against my AI
```

Add `--no-gui` to play in the terminal. Build in `Release` mode: without optimizations the search is very slow.

The number after `AI` selects the player:

| Id | Player |
|---|---|
| 0 | Alpha-beta with the test heuristic from the course |
| **1** | **Alpha-beta with move ordering (final version)** |
| 2 | Greedy, without search |
| 3 | Minimax, depth 4 |
| 4 | Alpha-beta |
| 5 | Probabilistic alpha-beta |
| 6 | Mixed: move ordering and probabilistic pruning |

All alpha-beta variants now use depth 7 and epsilon 0.5, not the values of every row in the results table.

## Structure

```
├── data/              textures, shaders and font
├── docs/              demo GIF
├── include/           headers of the game engine and interface
└── src/
    ├── personal/      my AI player: search and heuristic
    ├── model/         rules, board, dice and players
    ├── gui/           graphical interface
    ├── controller/    game menu
    ├── connection/    network play
    └── main.cpp
```

## Limitations

A later review of the code found four mistakes. I have left them as they were, because the results above were obtained with this version:

- **The heuristic does not see the rival's threats.** When it checks what the rival can capture, it looks at the rival's own pieces instead of mine. This is the most serious one.
- **The mixed variant is barely mixed.** After the first move it calls the ordering version, so probabilistic pruning only acts at the root. This matches its results, identical to move ordering.
- **The distance term loses precision.** It uses an integer division, so being 1 or 9 squares from the goal scores the same.
- **The node limit can discard the best move.** When it is reached, the move being considered replaces the best one found so far.

It also searches to a fixed depth. Iterative deepening would make better use of the node limit.

## Credits

- **Base code:** [practice 3 of the Artificial Intelligence course](https://github.com/ugr-ccia-IA/practica3) (2024/25), University of Granada, under the [MIT license](LICENSE). It includes the game engine, the interface, the test heuristic and the structure of `AIPlayer`. The course now uses a different game.
- **Changes to the base code:** I removed the sounds, the server settings and unused files, and replaced the font and some icons that could not be redistributed.
- **Font:** Liberation Sans, under its own [license](data/fonts/LICENSE-LiberationSans.txt).
