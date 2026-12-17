# Turtle Graphics Interpreter with Step-by-Step Playback (C++17 + SDL2)

An interpreter for a small turtle-graphics language. It parses `.turtle` programs into an AST, runs them with the **Visitor** pattern, and records every step with the **Memento** pattern. You can then play a drawing forward, pause it, rewind it, and scrub through it one command at a time in an SDL2 window.

<p>
  <img src="docs/square.png" alt="square.turtle" width="49%">
  <img src="docs/flower.png" alt="flower.turtle" width="49%">
</p>

## The language

```text
# Twelve diamonds sharing a vertex
REPEAT 12 {
    REPEAT 2 {
        FORWARD 65
        LEFT 60
        FORWARD 65
        LEFT 120
    }
    LEFT 30
}
```

The commands are `FORWARD n`, `BACKWARD n`, `LEFT deg`, `RIGHT deg`, `PENUP`, `PENDOWN` and `REPEAT n { ... }`, which can be nested. Comments start with `#`. Parse errors give the line and column, for example `Line 3, column 5: Unknown command 'FORWRD'`.

## Design

| Piece | Pattern / idea |
|---|---|
| `parser` | Hand-written tokenizer and recursive-descent parser that builds an AST (`Move`, `Turn`, `Pen`, `Repeat`) and keeps source positions. It guards against bad numbers, unbalanced braces and over-deep nesting. |
| `ast.h` | **Visitor** pattern: every command `accept`s a visitor, so new operations need no changes to the command classes. |
| `interpreter` | Two visitors over the same tree. A stepping visitor builds a `Trace` of saved states for playback. A distance visitor computes total travel and net displacement. |
| `turtle` | **Memento** pattern: `Turtle::save()` and `restore()` capture the pose, pen state and visible strokes. Snapshots share one stroke history rather than copying the whole drawing. |
| `Turtle` (abstract) | **Template method / test double**: `DrawingTurtle` records strokes, and `MockTurtle` in the tests runs the same logic with drawing turned off. |
| `canvas` | The only code that touches SDL2. It fits the drawing to the window and flips the y axis. The parser, turtle and interpreter don't depend on SDL at all. |

More detail is in [DESIGN.md](DESIGN.md).

## Build and run

Requires CMake 3.21+ and a C++17 compiler. If SDL2 isn't installed, CMake downloads and builds it automatically.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure      # 3 test suites

./build/turtle_graphics examples/flower.turtle            # open the player
./build/turtle_graphics --summary examples/square.turtle  # print stats only
```

**Controls:** Space to run or pause · ← / → to step back or forward · R to reset · F to finish · Esc to quit. You can also drop a `.turtle` file onto the window to load it.

To build only the core library and tests, without SDL, pass `-DTURTLE_BUILD_GUI=OFF`.

## Tests

- **Core** (`core_tests.cpp`): AST shape, loop expansion, mock vs. real turtle equivalence, memento playback bounds and rewind, zero-length moves, parser error messages, execution limits
- **Rendering** (`canvas_tests.cpp`): draws into an off-screen SDL surface and checks the pixels (pen-up leaves no ink, axis orientation, rewinding)
- **CLI** (`cli_test.cmake`): checks the `--summary` output for the square (400 units of travel, net displacement 0) and the error for a missing file

---
Coursework for an Advanced Object-Oriented Programming course.
