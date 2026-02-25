# While Language Abstract Interpreter 🚀

This project - Abstract Interpreter for the "While" programming language - is a static program analyzer written entirely in C++ that leverages purely mathematical models to figure out bounded integer limits inside loops and unexecuted code, before a program even executes.

It was created as part of the Homework 2 requirements for the Software Verification course (2025/26) at the University of Padova. 🎓

## Table of Contents
*   [What it does](#what-it-does)
*   [How it works](#how-it-works)
*   [Project Structure](#project-structure)
*   [Building the Project](#building-the-project)
*   [Usage](#usage)

## What it does

Instead of compiling code into machine code and testing what a program does with arbitrary specific inputs, this interpreter constructs an **Abstract Domain** (specifically, a Parametric Interval Domain `Int[m,n]`) and iterates through a massive flow graph of the program (the Control Flow Graph).

During those loops, it predicts the ranges of numbers that variables might take at any execution point. Once it calculates these finite "intervals," it can definitively say: "Yes, this `assert()` is mathematically 100% safe" or "Whoops, this `assert()` will fail here."

## How it works

1.  **Parsing**: Lex (Flex) and Yacc (Bison) parse incoming `.while` text files to build a massive **Abstract Syntax Tree (AST)**.
2.  **CFG Builder**: A Graph builder traverses that AST tree to output a **Control Flow Graph**, which models the linear branches (and loop cycles) that the program would naturally follow.
3.  **Solver (Chaotic Iterations)**: A Fixpoint solver traverses the paths on the CFG again and again, propagating minimum and maximum bounded intervals until everything stabilizes mathematically. It employs *Widening* (`∇`) methods to prevent infinite loop loops from crashing the computation, and optionally, *Narrowing* (`△`) to regain algebraic precision after a widened stabilization.

## Project Structure

This project follows strictly separated Standard C++ practices. Definitions live in headers (`.h`), and implementations execute from objects in sources (`.cpp`).

### Root Level
- `CMakeLists.txt`: The CMake build configuration file. Defines dependencies (Flex, Bison) and tells the compiler what files to stitch together.
- `.gitignore`: Files that we intentionally avoid pushing to Git (like generated build folders and temp binaries).
- `README.md`: You're reading it!

### `/src` (Implementation Details)
- `main.cpp`: The CLI entry point! It grabs arguments from the user context, kicks off parsing, builds the CFG, and runs the Fixpoint algorithm to output results.
- `ast.cpp`: Implements the Visitor pattern for Abstract Syntax Tree components, allowing traversing tools to hook into logic statements and variables.
- `ast_printer.cpp`: Traverses the AST structures and prints a human-verifiable visual log map of what the language parser found.
- `cfg/cfg.cpp`: Builds the mathematical Graph by visiting the AST node structs, laying down logic edges (`assume`/`assign` commands) and vertex points.
- `domains/interval.cpp`: The pure interval math (e.g. `[a, b] * [c, d]`), housing arithmetic overloads, equality/inequality filters, narrowing (`△`) and widening (`∇`) operations.
- `domains/abstract_state.cpp`: Connects the numerical `interval.cpp` definitions to actual string variable names (e.g. Maps `X -> [0, 5]`), and computes dynamic evaluations to shrink or expand limits (forward and backward condition semantics).
- `solver/solver.cpp`: The execution loop engine. Runs the CFG iterations back and forth ("chaotic iterations") applying widening rules on loop heads until mathematical properties are concretely proven.
- `parser/while.l`: The Flex instructions. Tells the lexer how to split raw code characters into individual tokens (`IF`, `WHILE`, `+`, `number`).
- `parser/while.y`: The Bison grammar. Tells the parser how those individual tokens should combine into valid C++ AST Objects.

### `/include` (The Architectures)
- `ast.h`: The blueprint definitions for every command or mathematical operation inside the While language text.
- `ast_printer.h`: Blueprint definitions for the AST Visualizer.
- `abstract_state.h`: The blueprint for variable mapping states.
- `interval.h`: The mathematical blueprints for defining non-relational infinite ranges (`[-∞, +∞]`).
- `cfg.h`: The blueprint definitions for paths and branches defining the execution layout of the script.
- `solver.h`: The blueprints for the Chaos iteration configuration logic.

### `/tests`
- Put `.while` scripts you want to analyze in here!

## Building the Project

Ensure you have CMake, Make, Flex, and Bison installed on your system.

```bash
# Create a build directory
mkdir build
cd build

# Make CMake generate compiling rules
cmake ..

# Compile the project into an executable
make
```

## Usage

Once built, you can run the `ai` binary tool from the build directory.

```bash
./ai ../tests/your_test_file.while
```

You can also pass arguments to adjust the algorithm parameters:

*   `--print-ast`: See what the initial parser syntax tree looks like visually.
*   `--print-cfg`: Prints out the branches inside the control flow graph.
*   `-m <num> -n <num>`: Restrict the initial domain interval bounds artificially.
*   `--no-widening`: Turns off infinite loop bounds guarantees (dangerous, technically).
*   `--narrowing`: Turn on narrowing algebra to claw back tightness in approximations.
*   `--narrowing-iters <num>`: Adjust the amount of times the narrowing phase loops (default: 3).
*   `--init "<state>"`: Pre-set custom boundary intervals for specific variables before analysis begins (e.g. `--init "X=[1,1] I=[0,0]"`).
*   `-v` or `--verbose`: Enables detailed operational logging.
*   `--trace`: Prints dense, line-by-line state change tracking during mathematical iterations.

Enjoy mathematically proving your code! 🚀
