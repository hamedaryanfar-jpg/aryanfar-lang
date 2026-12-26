# Contributing to Aryanfar

Thank you for your interest in contributing to the **Aryanfar Programming Language**!

## Development Setup

```bash
git clone https://github.com/hamedaryanfar-jpg/aryanfar-lang.git
cd aryanfar-lang
make test
```

## Project Layout
- `src/token.hpp`, `src/lexer.hpp` — Tokenizer
- `src/ast.hpp`, `src/parser.hpp` — AST & Recursive Descent Parser
- `src/checker.hpp` — Static Type, Tensor Shape & Effect Checker
- `src/codegen.hpp` — Zero-GC C11 + HTTP + SQLite + Reactive UI Code Generator
- `src/main.cpp` — CLI & Native Build Driver
- `runtime/af_gpu.m` — Apple Metal & Accelerate GPU Runtime
- `examples/` — End-to-end test & demo programs

## Guidelines
1. Keep the compiler **zero-dependency** (standard C++20 + OS native frameworks only).
2. Every new language feature must pass `make test` with **zero compiler warnings**.
3. Update `SPEC.md` and `aryanfar.llms.txt` whenever syntax or built-ins change.
