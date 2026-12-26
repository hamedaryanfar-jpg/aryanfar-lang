// Aryanfar Programming Language — Created by Hemed Aryanfar (2026-12-25)
#include "ast.hpp"
#include "checker.hpp"
#include "codegen.hpp"
#include "lexer.hpp"
#include "parser.hpp"

#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <unordered_set>
#include <vector>

namespace fs = std::filesystem;

static std::string readFileWithImports(const fs::path &path,
                                       std::unordered_set<std::string> &visited) {
  std::string canon = fs::weakly_canonical(path).string();
  if (!visited.insert(canon).second) return "";
  std::ifstream in(path);
  if (!in) {
    std::cerr << "Error: cannot open file '" << path.string() << "'\n";
    std::exit(1);
  }
  std::ostringstream out;
  std::string line;
  while (std::getline(in, line)) {
    std::string trimmed = line;
    size_t first = trimmed.find_first_not_of(" \t");
    if (first != std::string::npos) trimmed = trimmed.substr(first);
    if (trimmed.rfind("import \"", 0) == 0) {
      size_t endq = trimmed.find('"', 8);
      if (endq != std::string::npos) {
        std::string rel = trimmed.substr(8, endq - 8);
        fs::path impPath = path.parent_path() / rel;
        out << readFileWithImports(impPath, visited) << "\n";
        continue;
      }
    }
    out << line << "\n";
  }
  return out.str();
}

static std::string readFile(const std::string &path) {
  std::unordered_set<std::string> visited;
  return readFileWithImports(fs::path(path), visited);
}

static void printDiagnostics(const std::vector<aryanfar::Diagnostic> &diags,
                             const std::string &file, bool asJson) {
  if (asJson) {
    std::cout << "{\n  \"ok\": " << (diags.empty() ? "true" : "false")
              << ",\n  \"file\": \"" << aryanfar::jsonEscape(file)
              << "\",\n  \"diagnostics\": [";
    for (size_t i = 0; i < diags.size(); ++i) {
      const auto &d = diags[i];
      if (i)
        std::cout << ",";
      std::cout << "\n    {\"code\": \"" << d.code << "\", \"severity\": \""
                << d.severity << "\", \"line\": " << d.span.line
                << ", \"col\": " << d.span.col << ", \"message\": \""
                << aryanfar::jsonEscape(d.message) << "\", \"hint\": \""
                << aryanfar::jsonEscape(d.hint) << "\"}";
    }
    if (!diags.empty())
      std::cout << "\n  ";
    std::cout << "]\n}\n";
    return;
  }

  if (diags.empty()) {
    std::cout << "OK: " << file
              << " passed type, tensor-shape, and effect checks.\n";
    return;
  }
  for (const auto &d : diags) {
    std::cerr << file << ":" << d.span.line << ":" << d.span.col << ": "
              << d.severity << "[" << d.code << "]: " << d.message << "\n";
    if (!d.hint.empty()) {
      std::cerr << "  hint: " << d.hint << "\n";
    }
  }
}

static void printUsage() {
  std::cout
      << "Aryanfar Compiler v1.0 — Created by Hemed Aryanfar (2026-12-25)\n"
      << "Zero-GC, Full-Stack, Neural Nets, AI-Native, SQLite + Metal GPU + Polyglot FFI\n\n"
      << "Usage:\n"
      << "  aryanfar new   <project>                Create a new Full-Stack + AI "
         "starter project\n"
      << "  aryanfar check <file.af> [--json]      Type, tensor-shape & effect "
         "check\n"
      << "  aryanfar ast   <file.af>               Dump JSON AST for AI agents\n"
      << "  aryanfar build <file.af> [-o output]   Compile to native standalone "
         "binary\n"
      << "  aryanfar run   <file.af>               Compile and run immediately\n"
      << "  aryanfar emit-c <file.af>              Print generated C11 source\n";
}

static int scaffoldProject(const std::string& name) {
    fs::path dir(name);
    if (fs::exists(dir)) {
        std::cerr << "Error: directory '" << name << "' already exists.\n";
        return 1;
    }
    fs::create_directories(dir);
    std::ofstream out(dir / "app.af");
    out << "// " << name << " — Built with Aryanfar (Zero-GC Full-Stack + AI + SQLite)\n\n"
        << "server {\n"
        << "    port: 8080\n"
        << "}\n\n"
        << "schema AskRequest {\n"
        << "    question: str\n"
        << "}\n\n"
        << "schema Answer {\n"
        << "    summary: str\n"
        << "    confidence: f64\n"
        << "}\n\n"
        << "model Message {\n"
        << "    id: i64\n"
        << "    question: str\n"
        << "    answer: str\n"
        << "}\n\n"
        << "agent Assistant {\n"
        << "    model: \"local://af-mini\"\n"
        << "    system: \"You are a fast, helpful assistant for " << name << ".\"\n"
        << "    output: Answer\n"
        << "}\n\n"
        << "route POST \"/api/ask\" (req: AskRequest) -> Answer uses [ai, db] {\n"
        << "    let res = Assistant.run(req.question)\n"
        << "    let saved_id = Message.save(Message { id: 0, question: req.question, answer: res.summary })\n"
        << "    return res\n"
        << "}\n\n"
        << "route GET \"/api/history\" -> str uses [db] {\n"
        << "    return Message.all_json()\n"
        << "}\n\n"
        << "page \"/\" {\n"
        << "    title: \"" << name << " — Aryanfar App\"\n"
        << "    state question: str = \"\"\n"
        << "    state reply: str = \"Ask anything...\"\n"
        << "    state history: str = \"Click 'History' to view SQLite logs.\"\n\n"
        << "    layout column {\n"
        << "        badge \"Aryanfar v0.3 • Single Native Binary\"\n"
        << "        heading \"" << name << "\"\n"
        << "        input bind: question placeholder: \"Type your question...\"\n"
        << "        layout row {\n"
        << "            button \"Ask AI\" on_click: POST \"/api/ask\" body: { question: question } -> reply\n"
        << "            button \"History\" on_click: GET \"/api/history\" -> history\n"
        << "        }\n"
        << "        card {\n"
        << "            badge \"Response\"\n"
        << "            text reply\n"
        << "        }\n"
        << "        card {\n"
        << "            badge \"SQLite History\"\n"
        << "            text history\n"
        << "        }\n"
        << "    }\n"
        << "}\n";
    out.close();

  std::cout << "Created Aryanfar project: " << name << "/app.af\n\n"
            << "Next steps:\n"
            << "  cd " << name << "\n"
            << "  aryanfar run app.af\n";
  return 0;
}

int main(int argc, char **argv) {
  if (argc < 2) {
    printUsage();
    return 1;
  }

  std::string cmd = argv[1];
  if (cmd == "version" || cmd == "--version" || cmd == "-v") {
    std::cout << "aryanfar 1.0.0 — Created by Hemed Aryanfar (2026-12-25)\n";
    return 0;
  }
  if (argc < 3) {
    printUsage();
    return 1;
  }

  if (cmd == "new") {
    return scaffoldProject(argv[2]);
  }

  std::string file = argv[2];
  bool jsonMode = false;
  std::string outBin;

  for (int i = 3; i < argc; ++i) {
    std::string arg = argv[i];
    if (arg == "--json")
      jsonMode = true;
    else if (arg == "-o" && i + 1 < argc)
      outBin = argv[++i];
  }

  std::string src = readFile(file);
  aryanfar::Lexer lexer(src);
  auto tokens = lexer.tokenize();

  aryanfar::Parser parser(tokens);
  aryanfar::Program prog = parser.parseProgram();

  std::vector<aryanfar::Diagnostic> diags = parser.diagnostics();
  if (diags.empty()) {
    aryanfar::Checker checker(prog);
    checker.check();
    diags = checker.diagnostics();
  }

  if (cmd == "check") {
    printDiagnostics(diags, file, jsonMode);
    return diags.empty() ? 0 : 1;
  }

  if (cmd == "ast") {
    if (!diags.empty()) {
      printDiagnostics(diags, file, jsonMode);
      return 1;
    }
    std::cout << prog.toJson();
    return 0;
  }

  if (!diags.empty()) {
    printDiagnostics(diags, file, jsonMode);
    return 1;
  }

  aryanfar::Codegen gen(prog);
  std::string cCode = gen.generateC();

  if (cmd == "emit-c") {
    std::cout << cCode;
    return 0;
  }

  if (cmd == "build" || cmd == "run") {
    fs::create_directories(".af_build");
    std::string stem = fs::path(file).stem().string();
    std::string cPath = ".af_build/" + stem + ".c";
    if (outBin.empty()) {
      outBin = ".af_build/" + stem;
    }

    {
      std::ofstream out(cPath);
      out << cCode;
    }

        bool needsDb = false;
        for (const auto& s : prog.schemas) if (s.isModel) needsDb = true;
        bool needsGpu = false;
        for (const auto& f : prog.functions)
            for (const auto& e : f.effects) if (e == "gpu") needsGpu = true;
        for (const auto& r : prog.routes)
            for (const auto& e : r.effects) if (e == "gpu") needsGpu = true;

        std::string extraSources;
        std::string extraFlags = " -lm";
        std::unordered_set<std::string> linkedLibs;
        for (const auto& ex : prog.externs) {
            if (!ex.libName.empty()) {
                std::string lib = ex.libName;
                if (lib.rfind("lib", 0) == 0 && lib.size() > 3) lib = lib.substr(3);
                bool valid = !lib.empty();
                for (char ch : lib) {
                    if (!std::isalnum(static_cast<unsigned char>(ch)) && ch != '_' && ch != '-' && ch != '+') {
                        valid = false;
                        break;
                    }
                }
                if (valid && linkedLibs.insert(lib).second) {
                    extraFlags += " -l" + lib;
                }
            }
        }
        if (needsDb) {
            extraFlags += " -lsqlite3";
        }
        if (needsGpu) {
            fs::path exeDir = fs::weakly_canonical(argv[0]).parent_path();
            fs::path gpuSrc = exeDir.parent_path() / "runtime" / "af_gpu.m";
            if (!fs::exists(gpuSrc)) {
                const char* home = std::getenv("HOME");
                if (home) {
                    fs::path homeGpu = fs::path(home) / ".local" / "vex" / "runtime" / "af_gpu.m";
                    if (fs::exists(homeGpu)) gpuSrc = homeGpu;
                }
            }
            if (!fs::exists(gpuSrc)) gpuSrc = "runtime/af_gpu.m";
            extraSources += " \"" + gpuSrc.string() + "\"";
            extraFlags += " -framework Metal -framework Foundation -framework Accelerate";
        }

        std::string compileCmd = "clang -O3 -Wall -Wno-unused-function -Wno-unused-variable -Wno-parentheses-equality \"" +
                                 cPath + "\"" + extraSources + " -o \"" + outBin + "\"" + extraFlags;
        int rc = std::system(compileCmd.c_str());
        if (rc != 0) {
            std::cerr << "Native C compilation failed.\n";
            return 1;
        }

        if (cmd == "build") {
            std::cout << "Built native binary: " << outBin << "\n";
            return 0;
        }

        // run
        std::string runCmd = "\"" + outBin + "\"";
        int runRc = std::system(runCmd.c_str());
        return runRc == 0 ? 0 : 1;
    }

    printUsage();
    return 1;
}
