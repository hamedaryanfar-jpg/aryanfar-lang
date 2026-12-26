# Aryanfar Programming Language — Complete Specification (v1.0)

**Creator:** Hemed Aryanfar  
**Created:** December 25, 2026 (2026-12-25)  
**License:** MIT  

---

## 1. Compiler Architecture

Aryanfar is a native ahead-of-time (AOT) compiled language written in zero-dependency **C++20** with an **Objective-C / Apple Metal + Accelerate** GPU runtime.

```text
source.af (with imports)
   │
   ▼
[1] Lexer (src/lexer.hpp)        → Token stream
   │
   ▼
[2] Parser (src/parser.hpp)      → Typed AST (src/ast.hpp)
   │
   ▼
[3] Checker (src/checker.hpp)    → Static types + Tensor shapes + Effect sandbox + JSON diagnostics
   │
   ▼
[4] Codegen (src/codegen.hpp)    → Zero-GC C11 + Arena Allocator + HTTP Server + SQLite + Reactive HTML/JS
   │
   ▼
[5] Native Backend (clang -O3)   → Standalone native binary (~34–68 KB)
```

---

## 2. Memory Model (Zero GC)

- **Stack-first allocation**: Primitives, structs (`schema`/`model`), and fixed-size tensors (`tensor<f64, [N]>`, `tensor<f64, [R, C]>`) live directly on the stack.
- **Bump Arena Allocator (`af_alloc`)**: Dynamic strings, JSON serialization, and `matmul` output matrices use a 1 MB static bump arena with O(1) allocation and O(1) reset (`af_arena_reset()`) after every HTTP request. No garbage collector, no GC pauses.

---

## 3. Type System

| Type | Description |
| :--- | :--- |
| `i64` | 64-bit signed integer |
| `f64` | 64-bit floating-point number |
| `str` | UTF-8 string (`const char*`) |
| `bool` | Boolean (`true` / `false`) |
| `void` | No return value |
| `tensor<f64, [N]>` | Compile-time sized 1D tensor of length `N` |
| `tensor<f64, [R, C]>` | Compile-time sized 2D matrix (`R` rows × `C` columns, row-major) |
| `SchemaName` | User-defined `schema` or `model` struct |

---

## 4. Capability / Effect System (`uses [...]`)

All functions and routes are **pure by default**. Side effects must be declared explicitly using `uses [...]`, making AI-generated code auditable and safe:

| Effect | Required For |
| :--- | :--- |
| `io` | `print(...)` |
| `ai` | `AgentName.run(prompt)` |
| `db` | `ModelName.save(...)`, `ModelName.count()`, `ModelName.all_json()` |
| `gpu` | `dot_gpu(a, b)`, `gpu_name()` |
| `py` | `py_eval(code)` (Python / `pip` bridge) |
| `js` | `js_eval(code)` (Node.js / `npm` bridge) |

**Effect Propagation**: Calling any function that declares `uses [X]` requires the caller to also declare `uses [X]`.

---

## 5. Top-Level Declarations

### Multi-File Imports
```vex
import "./layers.af"
```

### Server Configuration
```vex
server {
    port: 8080
}
```

### Schemas (Shared Backend + Frontend + AI Types)
```vex
schema Answer {
    summary: str
    confidence: f64
}
```

### Persistent Models (Embedded SQLite `aryanfar.db`)
```vex
model QueryLog {
    id: i64
    question: str
    answer: str
}
```
Auto-generated methods (require `uses [db]`):
- `QueryLog.save(record) -> i64` (auto-creates table, inserts row, returns new ID)
- `QueryLog.count() -> i64`
- `QueryLog.all_json() -> str` (returns JSON array of up to 50 latest rows)

### AI Agents
```vex
agent Assistant {
    model: "local://aryanfar-mini-int4"
    system: "You are a concise engineering assistant."
    output: Answer
}
```
Invoke with `Assistant.run(prompt)` (requires `uses [ai]`).

### Native C / Rust / Zig / Go FFI (`extern c`)
```vex
extern c "libz" fn zlibVersion() -> str
extern c fn sqrt(x: f64) -> f64
```
Optional library string automatically links `-l<name>` with `clang`.

### Functions, Control Flow & Mutable Tensors
```vex
fn train_step(lr: f64) -> f64 {
    let w: tensor<f64, [2]> = [0.5, -0.5]
    for i in 0..2 {
        w[i] = w[i] - lr * 0.1
    }
    return sigmoid(w[0] + w[1])
}
```

### HTTP Routes
```vex
route GET "/api/health" -> str { return "ok" }
route POST "/api/ask" (req: AskRequest) -> Answer uses [ai] {
    return Assistant.run(req.question)
}
```

### Declarative Frontend Pages
```vex
page "/" {
    title: "Aryanfar App"
    state q: str = ""
    state out: str = "Ready."
    layout column {
        badge "Aryanfar v1.0"
        heading "Hello World"
        input bind: q placeholder: "Type here..."
        button "Send" on_click: POST "/api/ask" body: { question: q } -> out
        card { text out }
    }
}
```

---

## 6. Built-In Functions

| Function | Signature | Effect | Notes |
| :--- | :--- | :--- | :--- |
| `print(...)` | variadic → `void` | `io` | Prints primitives and JSON-encoded schemas |
| `dot(a, b)` | 1D tensors → `f64` | pure | Compile-time length match verified (`E313`) |
| `dot_gpu(a, b)` | 1D tensors → `f64` | `gpu` | Apple Metal Compute / Accelerate vDSP |
| `gpu_name()` | `() → str` | `gpu` | Returns detected GPU (e.g. `Apple M1`) |
| `matmul(a, b)` | `[M,K] × [K,N] → [M,N]` | pure | Compile-time inner-dimension check (`E314`) |
| `sum(t)` | tensor → `f64` | pure | Sums all elements |
| `relu(x)` | `f64 → f64` | pure | `max(0.0, x)` |
| `sigmoid(x)` | `f64 → f64` | pure | `1 / (1 + exp(-x))` |
| `tanh(x)` | `f64 → f64` | pure | Hyperbolic tangent |
| `exp(x)` | `f64 → f64` | pure | Exponential |
| `to_str(x)` | primitive → `str` | pure | String conversion |
| `py_eval(code)` | `str → str` | `py` | Runs Python code (`pip` ecosystem) |
| `js_eval(code)` | `str → str` | `js` | Runs Node.js code (`npm` ecosystem) |

---

## 7. CLI Reference & Error Codes

| Command | Description |
| :--- | :--- |
| `aryanfar new <name>` | Scaffold a Full-Stack + AI + SQLite starter app |
| `aryanfar check <file.af> [--json]` | Run type, tensor-shape & effect checks |
| `aryanfar ast <file.af>` | Dump JSON AST for AI agents and tooling |
| `aryanfar build <file.af> [-o bin]` | Compile to standalone native binary |
| `aryanfar run <file.af>` | Compile and run immediately |
| `aryanfar emit-c <file.af>` | Output generated C11 source |
| `aryanfar --version` | Print compiler version & creator signature |

### Key Diagnostic Codes (`--json`)
- `E100–E219`: Lexer & Parser syntax errors
- `E301–E309`: Unknown schema, variable, field, function, or method
- `E310–E315`: Compile-time tensor & matrix shape mismatches (`dot`, `dot_gpu`, `matmul`, activations)
- `E320`: Missing capability/effect annotation (`uses [io|ai|db|gpu|py|js]`)
- `E330–E333`: Frontend UI state binding errors
