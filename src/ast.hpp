// Aryanfar Programming Language — Created by Hemed Aryanfar (2026-12-25)
#pragma once
#include "token.hpp"
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace aryanfar {

inline std::string jsonEscape(const std::string &s) {
  std::string out;
  out.reserve(s.size() + 8);
  for (char c : s) {
    switch (c) {
    case '"':
      out += "\\\"";
      break;
    case '\\':
      out += "\\\\";
      break;
    case '\n':
      out += "\\n";
      break;
    case '\r':
      out += "\\r";
      break;
    case '\t':
      out += "\\t";
      break;
    default:
      out.push_back(c);
      break;
    }
  }
  return out;
}

struct TypeRef {
  std::string
      name; // "i64", "f64", "str", "bool", "void", "tensor", or SchemaName
  std::string elemType; // for tensor: "f64", "f32", "i64"
  int tensorSize = -1;  // total flat elements (1D: N, 2D: rows * cols)
  int tensorRows = -1;  // for 2D tensor<f64, [R, C]>
  int tensorCols = -1;  // for 2D tensor<f64, [R, C]>

  bool isTensor() const { return name == "tensor"; }
  bool is2D() const { return isTensor() && tensorRows > 0 && tensorCols > 0; }
  std::string str() const {
    if (is2D()) {
      return "tensor<" + elemType + ", [" + std::to_string(tensorRows) + ", " +
             std::to_string(tensorCols) + "]>";
    }
    if (isTensor()) {
      return "tensor<" + elemType + ", [" + std::to_string(tensorSize) + "]>";
    }
    return name;
  }
  bool equals(const TypeRef &o) const {
    return name == o.name && elemType == o.elemType &&
           tensorSize == o.tensorSize && tensorRows == o.tensorRows &&
           tensorCols == o.tensorCols;
  }
};

struct Expr {
  enum class Kind {
    IntLit,
    FloatLit,
    StringLit,
    BoolLit,
    Ident,
    Binary,
    Unary,
    Call,
    Member,
    Index,
    TensorLit,
    SchemaLit
  };

  Kind kind;
  Span span;

  // Payload
  long long intVal = 0;
  double floatVal = 0.0;
  std::string strVal;
  bool boolVal = false;

  std::string op;
  std::shared_ptr<Expr> left;
  std::shared_ptr<Expr> right;

  // Call / TensorLit / SchemaLit
  std::string calleeName;
  std::shared_ptr<Expr> calleeObj; // e.g., Assistant in Assistant.run(...)
  std::vector<std::shared_ptr<Expr>> args;
  std::vector<std::pair<std::string, std::shared_ptr<Expr>>>
      fields; // for SchemaLit

  // Filled by Checker
  TypeRef inferredType{"unknown", "", -1};
};

struct Stmt {
  enum class Kind { Let, Assign, IndexAssign, Return, If, ForRange, While, ExprStmt };

  Kind kind;
  Span span;

  std::string varName;
  bool hasExplicitType = false;
  TypeRef varType;
  std::shared_ptr<Expr> indexExpr; // for `arr[idx] = expr`
  std::shared_ptr<Expr> expr;
  std::shared_ptr<Expr> rangeEnd; // for `for i in start..end`

  std::vector<std::shared_ptr<Stmt>> thenBody;
  std::vector<std::shared_ptr<Stmt>> elseBody;
};

struct FieldDecl {
  std::string name;
  TypeRef type;
  Span span;
};

struct SchemaDecl {
  std::string name;
  std::vector<FieldDecl> fields;
  bool isModel = false; // true => persistent SQLite table (`model`)
  Span span;
};

struct ParamDecl {
  std::string name;
  TypeRef type;
  Span span;
};

struct FnDecl {
  std::string name;
  std::vector<ParamDecl> params;
  TypeRef returnType{"void", "", -1};
  std::vector<std::string> effects; // io, net, fs, gpu, ai
  std::vector<std::shared_ptr<Stmt>> body;
  Span span;
};

struct AgentDecl {
  std::string name;
  std::string model = "local://af-mini";
  std::string systemPrompt;
  std::string outputSchema; // optional schema name (or "str")
  Span span;
};

struct RouteDecl {
  std::string method; // GET, POST
  std::string path;   // "/api/ask"
  bool hasParam = false;
  ParamDecl param;
  TypeRef returnType{"str", "", -1};
  std::vector<std::string> effects;
  std::vector<std::shared_ptr<Stmt>> body;
  Span span;
};

struct StateDecl {
  std::string name;
  TypeRef type;
  std::string defaultLiteral;
  Span span;
};

struct UiNode {
  enum class Kind { Layout, Heading, Text, Badge, Input, Button, Card };
  Kind kind;
  Span span;

  std::string direction; // "column" or "row"
  std::string text;      // literal or state var name
  bool isStateRef = false;
  std::string bindState;   // for input
  std::string placeholder; // for input
  std::string apiMethod;   // for button on_click: POST/GET
  std::string apiPath;     // for button on_click: "/api/ask"
  std::vector<std::pair<std::string, std::string>>
      bodyFields;          // key -> stateVar
  std::string targetState; // -> reply
  std::vector<std::shared_ptr<UiNode>> children;
};

struct PageDecl {
  std::string path;
  std::string title = "Aryanfar App";
  std::vector<StateDecl> states;
  std::vector<std::shared_ptr<UiNode>> uiNodes;
  Span span;
};

struct ExternFnDecl {
  std::string abi = "c"; // "c"
  std::string libName;   // optional: e.g. "z" or "libz"
  std::string name;
  std::vector<ParamDecl> params;
  TypeRef returnType{"void", "", -1};
  Span span;
};

struct Program {
  int serverPort = 8080;
  std::vector<SchemaDecl> schemas;
  std::vector<AgentDecl> agents;
  std::vector<ExternFnDecl> externs;
  std::vector<FnDecl> functions;
  std::vector<RouteDecl> routes;
  std::vector<PageDecl> pages;

  std::string toJson() const {
    std::ostringstream os;
    os << "{\n";
    os << "  \"serverPort\": " << serverPort << ",\n";

    os << "  \"schemas\": [";
    for (size_t i = 0; i < schemas.size(); ++i) {
      if (i)
        os << ", ";
      os << "{\"name\": \"" << jsonEscape(schemas[i].name)
         << "\", \"isModel\": " << (schemas[i].isModel ? "true" : "false")
         << ", \"fields\": [";
      for (size_t j = 0; j < schemas[i].fields.size(); ++j) {
        if (j)
          os << ", ";
        os << "{\"name\": \"" << jsonEscape(schemas[i].fields[j].name)
           << "\", \"type\": \"" << jsonEscape(schemas[i].fields[j].type.str())
           << "\"}";
      }
      os << "]}";
    }
    os << "],\n";

    os << "  \"agents\": [";
    for (size_t i = 0; i < agents.size(); ++i) {
      if (i)
        os << ", ";
      os << "{\"name\": \"" << jsonEscape(agents[i].name) << "\", \"model\": \""
         << jsonEscape(agents[i].model) << "\", \"output\": \""
         << jsonEscape(agents[i].outputSchema) << "\"}";
    }
    os << "],\n";

    os << "  \"externs\": [";
    for (size_t i = 0; i < externs.size(); ++i) {
      if (i)
        os << ", ";
      os << "{\"abi\": \"" << jsonEscape(externs[i].abi) << "\", \"lib\": \""
         << jsonEscape(externs[i].libName) << "\", \"name\": \""
         << jsonEscape(externs[i].name) << "\", \"returnType\": \""
         << jsonEscape(externs[i].returnType.str()) << "\"}";
    }
    os << "],\n";

    os << "  \"functions\": [";
    for (size_t i = 0; i < functions.size(); ++i) {
      if (i)
        os << ", ";
      os << "{\"name\": \"" << jsonEscape(functions[i].name)
         << "\", \"returnType\": \""
         << jsonEscape(functions[i].returnType.str()) << "\", \"effects\": [";
      for (size_t j = 0; j < functions[i].effects.size(); ++j) {
        if (j)
          os << ", ";
        os << "\"" << jsonEscape(functions[i].effects[j]) << "\"";
      }
      os << "]}";
    }
    os << "],\n";

    os << "  \"routes\": [";
    for (size_t i = 0; i < routes.size(); ++i) {
      if (i)
        os << ", ";
      os << "{\"method\": \"" << jsonEscape(routes[i].method)
         << "\", \"path\": \"" << jsonEscape(routes[i].path)
         << "\", \"returnType\": \"" << jsonEscape(routes[i].returnType.str())
         << "\"}";
    }
    os << "],\n";

    os << "  \"pages\": [";
    for (size_t i = 0; i < pages.size(); ++i) {
      if (i)
        os << ", ";
      os << "{\"path\": \"" << jsonEscape(pages[i].path) << "\", \"title\": \""
         << jsonEscape(pages[i].title) << "\"}";
    }
    os << "]\n}\n";
    return os.str();
  }
};

} // namespace aryanfar
