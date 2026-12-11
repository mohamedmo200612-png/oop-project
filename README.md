# Tic-Tac-Toe (Project 3) - C++ / Win32

## Build and run (Code::Blocks, Windows)
1. File > New > Project > Empty project.
2. Add `main.cpp` and `game.h` (not `tests.cpp`).
3. Settings > Compiler: enable C++11.
4. Project > Properties > Build targets > Type: GUI application.
5. Build and run (F9).

## Tests
    g++ -std=c++11 tests.cpp -o tests
    tests

| Test | Expected |
|---|---|
| 8 winning lines for X and O | winner detected |
| All 16 full boards with no line | draw |
| Taken cell / index 9 | exception |
| Medium: own two in a row / opponent's | wins / blocks |
| Hard against every possible game | never loses |

## Minimax
The computer tries every free cell, then assumes the opponent answers with their best move, down to the end of the game.
A loss for the side to move is negative, a draw is 0, and each level flips the sign (negamax form of Minimax).
The score includes the number of free cells, so faster wins and slower losses are preferred.

## OOP concepts
- Abstraction: `Player` and `Strategy` are abstract.
- Inheritance: `HumanPlayer`, `ComputerPlayer`, and the strategy classes.
- Polymorphism: `Game` calls `chooseMove` on any `Player`.
- Encapsulation: the board changes only through `place`, `clear` and `reset`.
- Strategy pattern: difficulty changes without editing `ComputerPlayer`.
