# Aryanfar Programming Language (v1.0)

**Created by Hemed Aryanfar — December 25, 2026**

> **One simple `.af` file → One standalone ~68 KB native binary.**
> Zero Garbage Collector • Native Neural Networks (`matmul`, `relu`, `sigmoid`) • Full-Stack Web UI + HTTP API • Zero-Config Embedded SQLite • Apple Metal GPU & Accelerate • Polyglot FFI (`C / C++ / Rust / Zig / Python / Node.js`) • Built for Humans & AI Agents.

---

## Why Aryanfar?

Modern software development is fragmented across slow interpreters, gigabyte containers, and fragile dependency trees. **Aryanfar** unifies systems performance, neural-network math, full-stack web apps, databases, and AI agents into **one ultra-simple, strictly-checked language** compiled directly to native machine code (`C11 + clang -O3`).

| Metric | Python + FastAPI + Next.js + Docker | **Aryanfar v1.0** |
| :--- | :--- | :--- |
| **Deployment Size** | ~1.2 GB | **~34–68 KB** (single binary) |
| **Cold Start Time** | Seconds | **< 1 ms** |
| **Memory Footprint** | ~400 MB RAM + GC pauses | **~2 MB RAM** (Zero-GC Arena) |
| **Files / Boilerplate** | Dozens of files + `node_modules` | **1 `.af` file** |
| **Tensor Shape Bugs** | Crash at runtime after hours | **Caught at compile time** |
| **Agent Sandboxing** | Heavy Docker containers | **Compile-time `uses [...]` effects** |

---

## Core Capabilities

1. **Zero-GC Native Performance**: Compiles directly to optimized C11 machine code with stack-first + O(1) bump-arena memory management.
2. **Native Neural Networks & 2D Tensors**: Compile-time shape-checked 1D & 2D tensors (`tensor<f64, [R, C]>`), `matmul`, `dot`, `relu`, `sigmoid`, `tanh`, `exp`, and mutable weight indexing (`w[i] = ...`) for native Backpropagation & Gradient Descent.
3. **Hardware GPU Acceleration**: Built-in Apple Silicon **Metal Compute Shaders** & **Accelerate vDSP** (`dot_gpu`, `gpu_name`) with automatic small/large workload dispatch.
4. **Full-Stack in One File**: Write backend HTTP `route`s and declarative reactive frontend `page`s together — compiled into a single standalone native binary with zero npm/React overhead.
5. **Zero-Config Embedded SQLite (`model`)**: Declare persistent tables like structs; Aryanfar auto-creates tables and generates `.save()`, `.count()`, and `.all_json()`.
6. **First-Class AI Agents (`agent`)**: Typed structured outputs, instant `<1ms` local offline engine, and plug-and-play connection to any OpenAI-compatible LLM (Ollama, vLLM, OpenAI, Gemini).
7. **Polyglot Ecosystem Interop**:
   - **Zero-Overhead Native FFI (`extern c`)**: Call C, C++, Rust, Zig, and Go libraries directly.
   - **Python & Node.js Bridges (`py_eval`, `js_eval`)**: Tap into `pip` (PyTorch, NumPy) and `npm` whenever needed — with zero overhead when unused.
8. **AI-Agent First Tooling**: Machine-readable JSON diagnostics (`aryanfar check --json`), JSON AST dump (`aryanfar ast`), and a sub-900-token LLM cheat-sheet ([aryanfar.llms.txt](aryanfar.llms.txt)).

---

## Installation (10 Seconds)

### Requirements
- macOS or Linux with `clang++` / `clang` (Xcode Command Line Tools on macOS)

### One-Line Install (macOS / Linux)
```bash
curl -fsSL https://raw.githubusercontent.com/hamedaryanfar-jpg/aryanfar-lang/main/install.sh | sh
```

### Or Install from Source
```bash
git clone https://github.com/hamedaryanfar-jpg/aryanfar-lang.git
cd aryanfar-lang
make install
```

### Quick Start (30 Seconds)
```bash
# 1. Scaffold a new Full-Stack + AI + SQLite project
aryanfar new myapp
cd myapp

# 2. Run immediately (compiles to native binary & starts server on :8080)
aryanfar run app.af

# 3. Build a standalone production binary (~68 KB, zero dependencies!)
aryanfar build app.af -o myapp
./myapp
```

---

## Examples Showcase

### 1. Train a 2-Layer Neural Network (MLP) from Scratch ([examples/neural_net.af](examples/neural_net.af))
```vex
fn main() uses [io] {
    // Compile-time shape-checked 2D Matrix Multiplication
    let a: tensor<f64, [2, 3]> = [1.0, 2.0, 3.0, 4.0, 5.0, 6.0]
    let b: tensor<f64, [3, 2]> = [7.0, 8.0, 9.0, 10.0, 11.0, 12.0]
    let c = matmul(a, b)
    print("c[0,0]:", c[0])
}
```
Run the full 5,000-epoch XOR neural network trainer:
```bash
./bin/aryanfar run examples/neural_net.af
```

### 2. Full-Stack Web App + AI Agent + SQLite + Apple Metal GPU ([examples/v02_studio.af](examples/v02_studio.af))
```vex
server { port: 8080 }
schema AskRequest { question: str }
schema Answer { summary: str, confidence: f64 }
model QueryLog { id: i64, question: str, answer: str }

agent Assistant {
    model: "local://aryanfar-mini-int4"
    system: "You are an ultra-fast native engineering AI."
    output: Answer
}

route POST "/api/ask" (req: AskRequest) -> Answer uses [ai, db] {
    let res = Assistant.run(req.question)
    let id = QueryLog.save(QueryLog { id: 0, question: req.question, answer: res.summary })
    return res
}

page "/" {
    title: "Aryanfar AI Studio"
    state question: str = ""
    state reply: str = "Ask anything..."
    layout column {
        heading "Aryanfar Full-Stack AI Studio"
        input bind: question placeholder: "Ask the agent..."
        button "Ask Agent" on_click: POST "/api/ask" body: { question: question } -> reply
        card { text reply }
    }
}
```

### 3. Polyglot Interop: C + Python + Node.js in One File ([examples/polyglot.af](examples/polyglot.af))
```vex
extern c "libz" fn zlibVersion() -> str
extern c fn sqrt(x: f64) -> f64

fn main() uses [io, py, js] {
    print("Native C libz:", zlibVersion())
    print("Python mean:", py_eval("import statistics; print(statistics.mean([10, 20, 30, 40]))"))
    print("Node.js sha256:", js_eval("const c = require('crypto'); console.log(c.createHash('sha256').update('aryanfar').digest('hex').slice(0,16))"))
}
```

---

## Connecting Any Live LLM

By default, `agent` blocks run with Aryanfar's instant built-in local engine (`<1ms`). To connect **Ollama, vLLM, OpenAI, Gemini**, or any OpenAI-compatible API:
```bash
export ARYANFAR_LLM_URL="http://localhost:11434/v1/chat/completions"
export ARYANFAR_API_KEY="optional-key"
./myapp
```

---

## Documentation
- **[SPEC.md](SPEC.md)** — Complete v1.0 Language Reference, Type/Effect System, Compiler Architecture & Error Codes
- **[aryanfar.llms.txt](aryanfar.llms.txt)** — Sub-900-token context file for LLMs & AI coding agents
- **[CONTRIBUTING.md](CONTRIBUTING.md)** — How to contribute to Aryanfar

## License
MIT License — Copyright (c) 2026 **Hemed Aryanfar** (Created: 2026-12-25). See [LICENSE](LICENSE).
