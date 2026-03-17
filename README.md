# While Language Abstract Interpreter

A static program analyzer for the "While" programming language, written in C++. It uses abstract interpretation to infer numeric invariants — variable ranges, divisibility properties — at every program point, without executing the program.

Homework 2 for Software Verification (2025/26), University of Padova.

## What It Does

Given a `.while` program, the interpreter:

1. **Parses** it into an AST using Flex/Bison.
2. **Builds a Control Flow Graph** (CFG) with labeled edges for assignments, assumptions, and assertions.
3. **Computes a fixpoint** over the CFG using chaotic iterations, widening, and (optionally) narrowing.
4. **Reports invariants** at each program point, verifies assertions, and checks for division by zero.

Two abstract domains are supported:

- **Interval** (`Int[m,n]`): tracks lower and upper bounds for each variable. Supports configurable domain bounds, widening, and narrowing.
- **Congruence** (`aZ+b`): tracks divisibility properties (e.g., "X is always even"). Useful for proving modular arithmetic invariants.

Backward constraint propagation (HC4-revise, following Mine's tutorial section 4.6) refines variable bounds through arbitrary arithmetic expressions in conditions — not just simple `X < 5` guards, but expressions like `X - Y + 3 < 0`.

## Project Structure

```
include/
  ast.h              AST node definitions (expressions, conditions, statements)
  ast_printer.h      AST pretty-printer (visitor)
  cfg.h              Control flow graph: nodes, arcs, builder
  abstract_value.h   Documented interface that abstract domains must satisfy
  abstract_state.h   AbstractState<B> — maps variables to abstract values (template, header-only)
  interval.h         Interval domain [lo, hi]
  congruence.h       Congruence domain aZ+b
  solver.h           FixpointSolver<B> — chaotic iteration engine (template, header-only)

src/
  main.cpp           CLI entry point, argument parsing, domain dispatch
  ast.cpp            AST visitor accept() implementations
  ast_printer.cpp    AST printer implementation
  cfg/cfg.cpp        CFG construction from AST
  domains/
    interval.cpp     Interval arithmetic, lattice ops, filters
    congruence.cpp   Congruence arithmetic, lattice ops (GCD/LCM/CRT)
  parser/
    while.l          Flex lexer specification
    while.y          Bison grammar specification

tests/               Sample .while programs for testing
```

`AbstractState` and `FixpointSolver` are class templates parameterized by the abstract domain `B`. All their implementation lives in the headers. The concrete domain (`Interval` or `Congruence`) is selected at runtime via `--domain` and instantiated in `main.cpp`.

## Building

Requires CMake (>= 3.15), a C++17 compiler, Flex, and Bison.

```bash
mkdir build && cd build
cmake ..
make
```

## Usage

```bash
./ai [OPTIONS] <input.while>
```

### Options

| Flag | Description |
|---|---|
| `--print-ast` | Print the parsed AST |
| `--print-cfg` | Print the control flow graph |
| `--domain <name>` | Abstract domain: `interval` (default) or `congruence` |
| `-m <min>` | Lower bound for interval domain |
| `-n <max>` | Upper bound for interval domain |
| `--no-widening` | Disable widening |
| `--narrowing` | Enable narrowing phase |
| `--narrowing-iters <n>` | Narrowing iterations (default: 3) |
| `--init "<state>"` | Initial variable bounds, e.g. `"X=[1,1] I=[0,0]"` |
| `-v, --verbose` | Verbose output |
| `--trace` | Trace each fixpoint iteration |

### Examples

```bash
# Basic interval analysis
./ai tests/test1.while

# With narrowing for tighter bounds
./ai tests/test_narrowing.while --narrowing

# Bounded domain [0, 100]
./ai -m 0 -n 100 tests/test2.while

# Congruence analysis (track even/odd, modular properties)
./ai --domain congruence tests/test_congruence_basic.while

# Pre-set initial variable ranges
./ai --init "X=[0,10] Y=[3,8]" tests/test_backward_var_var.while
```
