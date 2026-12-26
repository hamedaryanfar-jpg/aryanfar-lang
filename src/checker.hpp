// Aryanfar Programming Language — Created by Hemed Aryanfar (2026-12-25)
#pragma once
#include "ast.hpp"
#include "parser.hpp"
#include <unordered_map>
#include <unordered_set>

namespace aryanfar {

class Checker {
public:
  explicit Checker(Program &prog) : prog_(prog) {}

  void check() {
    for (const auto &s : prog_.schemas) {
      schemas_[s.name] = &s;
    }
    for (const auto &a : prog_.agents) {
      agents_[a.name] = &a;
      if (!a.outputSchema.empty() && a.outputSchema != "str" &&
          !schemas_.count(a.outputSchema)) {
        addError("E301", a.span,
                 "Agent '" + a.name + "' references unknown output schema '" +
                     a.outputSchema + "'",
                 "Define `schema " + a.outputSchema +
                     " { ... }` or set `output: str`.");
      }
    }
    for (const auto &f : prog_.functions) {
      functions_[f.name] = &f;
    }
    for (const auto &ex : prog_.externs) {
      externs_[ex.name] = &ex;
    }

    for (auto &f : prog_.functions) {
      checkFn(f);
    }
    for (auto &r : prog_.routes) {
      checkRoute(r);
    }
    for (const auto &p : prog_.pages) {
      checkPage(p);
    }
  }

  const std::vector<Diagnostic> &diagnostics() const { return diags_; }

private:
  Program &prog_;
  std::vector<Diagnostic> diags_;
  std::unordered_map<std::string, const SchemaDecl *> schemas_;
  std::unordered_map<std::string, const AgentDecl *> agents_;
  std::unordered_map<std::string, const FnDecl *> functions_;
  std::unordered_map<std::string, const ExternFnDecl *> externs_;

  std::unordered_map<std::string, TypeRef> locals_;
  std::unordered_set<std::string> currentEffects_;
  std::string currentOwnerName_;

  void addError(const std::string &code, Span sp, const std::string &msg,
                const std::string &hint) {
    diags_.push_back(Diagnostic{code, "error", sp, msg, hint});
  }

  void requireEffect(const std::string &eff, Span sp,
                     const std::string &action) {
    if (!currentEffects_.count(eff)) {
      addError("E320", sp,
               "Effect '" + eff + "' is required for " + action + " inside '" +
                   currentOwnerName_ + "'",
               "Add `uses [" + eff + "]` to the signature of '" +
                   currentOwnerName_ + "'.");
    }
  }

  void checkFn(FnDecl &f) {
    locals_.clear();
    currentEffects_.clear();
    currentOwnerName_ = f.name;
    for (const auto &e : f.effects)
      currentEffects_.insert(e);
    for (const auto &p : f.params)
      locals_[p.name] = p.type;
    for (auto &st : f.body)
      checkStmt(st, f.returnType);
  }

  void checkRoute(RouteDecl &r) {
    locals_.clear();
    currentEffects_.clear();
    currentOwnerName_ = r.method + " " + r.path;
    for (const auto &e : r.effects)
      currentEffects_.insert(e);
    if (r.hasParam) {
      locals_[r.param.name] = r.param.type;
    }
    for (auto &st : r.body)
      checkStmt(st, r.returnType);
  }

  void checkPage(const PageDecl &p) {
    std::unordered_set<std::string> stateNames;
    for (const auto &st : p.states)
      stateNames.insert(st.name);
    for (const auto &n : p.uiNodes)
      checkUiNode(n, stateNames);
  }

  void checkUiNode(const std::shared_ptr<UiNode> &n,
                   const std::unordered_set<std::string> &states) {
    if (n->isStateRef && !states.count(n->text)) {
      addError("E330", n->span,
               "UI element references unknown state '" + n->text + "'",
               "Declare `state " + n->text + ": str = \"\"` in this page.");
    }
    if (n->kind == UiNode::Kind::Input && !n->bindState.empty() &&
        !states.count(n->bindState)) {
      addError("E331", n->span,
               "Input binds to unknown state '" + n->bindState + "'",
               "Declare `state " + n->bindState +
                   ": str = \"\"` in this page.");
    }
    if (n->kind == UiNode::Kind::Button) {
      if (!n->targetState.empty() && !states.count(n->targetState)) {
        addError("E332", n->span,
                 "Button target '-> " + n->targetState +
                     "' references unknown state",
                 "Declare `state " + n->targetState +
                     ": str = \"\"` in this page.");
      }
      for (const auto &bf : n->bodyFields) {
        if (!states.count(bf.second)) {
          addError("E333", n->span,
                   "Button body references unknown state '" + bf.second + "'",
                   "Declare `state " + bf.second +
                       ": str = \"\"` in this page.");
        }
      }
    }
    for (const auto &c : n->children)
      checkUiNode(c, states);
  }

  void checkStmt(const std::shared_ptr<Stmt> &st, const TypeRef &expectedRet) {
    switch (st->kind) {
    case Stmt::Kind::Let: {
      TypeRef initT = checkExpr(st->expr);
      if (st->hasExplicitType) {
        if (st->varType.isTensor() && initT.isTensor()) {
          if (st->varType.tensorSize != initT.tensorSize) {
            addError("E310", st->span,
                     "Tensor shape mismatch for '" + st->varName +
                         "': expected [" +
                         std::to_string(st->varType.tensorSize) +
                         "] but got [" + std::to_string(initT.tensorSize) + "]",
                     "Ensure the tensor literal has exactly " +
                         std::to_string(st->varType.tensorSize) + " elements.");
          }
        }
        locals_[st->varName] = st->varType;
      } else {
        locals_[st->varName] = initT;
        st->varType = initT;
      }
      break;
    }
    case Stmt::Kind::Assign: {
      if (!locals_.count(st->varName)) {
        addError("E302", st->span,
                 "Assignment to undeclared variable '" + st->varName + "'",
                 "Declare it first with `let " + st->varName + " = ...`.");
      }
      checkExpr(st->expr);
      break;
    }
    case Stmt::Kind::IndexAssign: {
      if (!locals_.count(st->varName)) {
        addError("E302", st->span,
                 "Indexed assignment to undeclared tensor '" + st->varName + "'",
                 "Declare it first with `let " + st->varName + ": tensor<f64, [N]> = [...]`.");
      }
      checkExpr(st->indexExpr);
      checkExpr(st->expr);
      break;
    }
    case Stmt::Kind::Return: {
      if (st->expr) {
        TypeRef rt = checkExpr(st->expr);
        if (expectedRet.name != "void" && rt.name != "unknown" &&
            !rt.equals(expectedRet)) {
          // Allow i64 -> f64 promotion
          if (!(expectedRet.name == "f64" && rt.name == "i64")) {
            addError("E303", st->span,
                     "Return type mismatch: expected '" + expectedRet.str() +
                         "' but got '" + rt.str() + "'",
                     "Return a value of type '" + expectedRet.str() +
                         "' or update the return type.");
          }
        }
      }
      break;
    }
    case Stmt::Kind::If: {
      checkExpr(st->expr);
      for (auto &s : st->thenBody)
        checkStmt(s, expectedRet);
      for (auto &s : st->elseBody)
        checkStmt(s, expectedRet);
      break;
    }
    case Stmt::Kind::ForRange: {
      checkExpr(st->expr);
      checkExpr(st->rangeEnd);
      locals_[st->varName] = TypeRef{"i64", "", -1};
      for (auto &s : st->thenBody)
        checkStmt(s, expectedRet);
      break;
    }
    case Stmt::Kind::While: {
      checkExpr(st->expr);
      for (auto &s : st->thenBody)
        checkStmt(s, expectedRet);
      break;
    }
    case Stmt::Kind::ExprStmt:
      checkExpr(st->expr);
      break;
    }
  }

  TypeRef checkExpr(const std::shared_ptr<Expr> &e) {
    if (!e)
      return TypeRef{"void", "", -1};
    switch (e->kind) {
    case Expr::Kind::IntLit:
      e->inferredType = TypeRef{"i64", "", -1};
      return e->inferredType;
    case Expr::Kind::FloatLit:
      e->inferredType = TypeRef{"f64", "", -1};
      return e->inferredType;
    case Expr::Kind::StringLit:
      e->inferredType = TypeRef{"str", "", -1};
      return e->inferredType;
    case Expr::Kind::BoolLit:
      e->inferredType = TypeRef{"bool", "", -1};
      return e->inferredType;
    case Expr::Kind::Ident: {
      if (locals_.count(e->strVal)) {
        e->inferredType = locals_[e->strVal];
        return e->inferredType;
      }
      if (agents_.count(e->strVal)) {
        e->inferredType = TypeRef{"agent:" + e->strVal, "", -1};
        return e->inferredType;
      }
      if (schemas_.count(e->strVal) && schemas_[e->strVal]->isModel) {
        e->inferredType = TypeRef{"model:" + e->strVal, "", -1};
        return e->inferredType;
      }
      addError("E304", e->span, "Undefined identifier '" + e->strVal + "'",
               "Declare '" + e->strVal + "' with `let` or check spelling.");
      return TypeRef{"unknown", "", -1};
    }
    case Expr::Kind::TensorLit: {
      for (auto &el : e->args)
        checkExpr(el);
      e->inferredType =
          TypeRef{"tensor", "f64", static_cast<int>(e->args.size())};
      return e->inferredType;
    }
    case Expr::Kind::SchemaLit: {
      if (!schemas_.count(e->calleeName)) {
        addError("E305", e->span, "Unknown schema '" + e->calleeName + "'",
                 "Define `schema " + e->calleeName + " { ... }` first.");
        return TypeRef{"unknown", "", -1};
      }
      for (auto &f : e->fields)
        checkExpr(f.second);
      e->inferredType = TypeRef{e->calleeName, "", -1};
      return e->inferredType;
    }
    case Expr::Kind::Member: {
      TypeRef objT = checkExpr(e->left);
      if (schemas_.count(objT.name)) {
        for (const auto &f : schemas_[objT.name]->fields) {
          if (f.name == e->strVal) {
            e->inferredType = f.type;
            return f.type;
          }
        }
        addError("E306", e->span,
                 "Schema '" + objT.name + "' has no field '" + e->strVal + "'",
                 "Check the field definitions in `schema " + objT.name + "`.");
      }
      return TypeRef{"unknown", "", -1};
    }
    case Expr::Kind::Index: {
      TypeRef arrT = checkExpr(e->left);
      checkExpr(e->right);
      if (arrT.isTensor()) {
        e->inferredType = TypeRef{arrT.elemType, "", -1};
        return e->inferredType;
      }
      return TypeRef{"f64", "", -1};
    }
    case Expr::Kind::Unary: {
      TypeRef t = checkExpr(e->left);
      e->inferredType = (e->op == "!") ? TypeRef{"bool", "", -1} : t;
      return e->inferredType;
    }
    case Expr::Kind::Binary: {
      TypeRef lt = checkExpr(e->left);
      TypeRef rt = checkExpr(e->right);
      if (e->op == "==" || e->op == "!=" || e->op == "<" || e->op == "<=" ||
          e->op == ">" || e->op == ">=" || e->op == "&&" || e->op == "||") {
        e->inferredType = TypeRef{"bool", "", -1};
      } else if (lt.name == "str" || rt.name == "str") {
        e->inferredType = TypeRef{"str", "", -1};
      } else if (lt.name == "f64" || rt.name == "f64") {
        e->inferredType = TypeRef{"f64", "", -1};
      } else {
        e->inferredType = lt;
      }
      return e->inferredType;
    }
    case Expr::Kind::Call: {
      // Method call: Agent.run(prompt)
      if (e->calleeObj) {
        TypeRef objT = checkExpr(e->calleeObj);
        for (auto &a : e->args)
          checkExpr(a);
        if (objT.name.rfind("agent:", 0) == 0 && e->calleeName == "run") {
          std::string agentName = objT.name.substr(6);
          requireEffect("ai", e->span,
                        "calling agent '" + agentName + ".run(...)'");
          const AgentDecl *ag = agents_[agentName];
          std::string outName =
              ag->outputSchema.empty() ? "str" : ag->outputSchema;
          e->inferredType = TypeRef{outName, "", -1};
          return e->inferredType;
        }
        if (objT.name.rfind("model:", 0) == 0) {
          std::string modelName = objT.name.substr(6);
          requireEffect("db", e->span,
                        "database operation '" + modelName + "." +
                            e->calleeName + "(...)'");
          if (e->calleeName == "save" || e->calleeName == "count") {
            e->inferredType = TypeRef{"i64", "", -1};
            return e->inferredType;
          }
          if (e->calleeName == "all_json") {
            e->inferredType = TypeRef{"str", "", -1};
            return e->inferredType;
          }
          addError("E309", e->span,
                   "Unknown model method '" + e->calleeName + "'",
                   "Models support: .save(record), .count(), .all_json().");
          return TypeRef{"unknown", "", -1};
        }
        addError("E307", e->span, "Unknown method '" + e->calleeName + "'",
                 "Agents support `.run(prompt)` and models support `.save()`, "
                 "`.count()`, `.all_json()`.");
        return TypeRef{"unknown", "", -1};
      }

      // Builtins
      if (e->calleeName == "print") {
        requireEffect("io", e->span, "calling 'print(...)'");
        for (auto &a : e->args)
          checkExpr(a);
        e->inferredType = TypeRef{"void", "", -1};
        return e->inferredType;
      }
      if (e->calleeName == "dot" || e->calleeName == "dot_gpu") {
        if (e->calleeName == "dot_gpu") {
          requireEffect("gpu", e->span, "GPU tensor kernel 'dot_gpu(...)'");
        }
        if (e->args.size() != 2) {
          addError("E311", e->span,
                   e->calleeName + "(a, b) expects exactly 2 tensor arguments",
                   "Pass two 1D tensors of matching size.");
          return TypeRef{"f64", "", -1};
        }
        TypeRef aT = checkExpr(e->args[0]);
        TypeRef bT = checkExpr(e->args[1]);
        if (!aT.isTensor() || !bT.isTensor()) {
          addError("E312", e->span,
                   e->calleeName + "(a, b) requires tensor arguments",
                   "Use tensor<f64, [N]> literals like [1.0, 2.0].");
        } else if (aT.tensorSize != bT.tensorSize) {
          addError("E313", e->span,
                   "Compile-time tensor shape mismatch in " + e->calleeName +
                       "(): [" + std::to_string(aT.tensorSize) + "] vs [" +
                       std::to_string(bT.tensorSize) + "]",
                   "Both tensors in " + e->calleeName +
                       "(a, b) must have the same compile-time length.");
        }
        e->inferredType = TypeRef{"f64", "", -1};
        return e->inferredType;
      }
      if (e->calleeName == "gpu_name") {
        requireEffect("gpu", e->span, "querying GPU device 'gpu_name()'");
        e->inferredType = TypeRef{"str", "", -1};
        return e->inferredType;
      }
      if (e->calleeName == "py_eval") {
        requireEffect("py", e->span, "Python polyglot call 'py_eval(...)'");
        for (auto &a : e->args)
          checkExpr(a);
        e->inferredType = TypeRef{"str", "", -1};
        return e->inferredType;
      }
      if (e->calleeName == "js_eval") {
        requireEffect("js", e->span, "Node.js polyglot call 'js_eval(...)'");
        for (auto &a : e->args)
          checkExpr(a);
        e->inferredType = TypeRef{"str", "", -1};
        return e->inferredType;
      }
      if (e->calleeName == "sum") {
        if (e->args.size() == 1)
          checkExpr(e->args[0]);
        e->inferredType = TypeRef{"f64", "", -1};
        return e->inferredType;
      }
      if (e->calleeName == "relu" || e->calleeName == "sigmoid" ||
          e->calleeName == "tanh" || e->calleeName == "exp") {
        if (e->args.size() != 1) {
          addError("E315", e->span,
                   e->calleeName + "(x) expects 1 numeric argument",
                   "Pass a single f64 value.");
        } else {
          checkExpr(e->args[0]);
        }
        e->inferredType = TypeRef{"f64", "", -1};
        return e->inferredType;
      }
      if (e->calleeName == "matmul") {
        if (e->args.size() != 2) {
          addError("E314", e->span, "matmul(a, b) expects 2 two-dimensional tensors",
                   "Pass tensor<f64, [M, K]> and tensor<f64, [K, N]>.");
          return TypeRef{"unknown", "", -1};
        }
        TypeRef aT = checkExpr(e->args[0]);
        TypeRef bT = checkExpr(e->args[1]);
        if (!aT.is2D() || !bT.is2D()) {
          addError("E314", e->span,
                   "matmul(a, b) requires 2D tensors tensor<f64, [R, C]>",
                   "Annotate both matrices with 2D shapes like tensor<f64, [2, 3]>.");
          return TypeRef{"unknown", "", -1};
        }
        if (aT.tensorCols != bT.tensorRows) {
          addError("E314", e->span,
                   "Compile-time matrix shape mismatch in matmul(): [" +
                       std::to_string(aT.tensorRows) + ", " + std::to_string(aT.tensorCols) +
                       "] x [" + std::to_string(bT.tensorRows) + ", " +
                       std::to_string(bT.tensorCols) + "]",
                   "Inner dimensions must match: left cols (" +
                       std::to_string(aT.tensorCols) + ") must equal right rows (" +
                       std::to_string(bT.tensorRows) + ").");
        }
        TypeRef outT{"tensor", "f64", aT.tensorRows * bT.tensorCols, aT.tensorRows, bT.tensorCols};
        e->inferredType = outT;
        return outT;
      }
      if (e->calleeName == "to_str") {
        if (e->args.size() == 1)
          checkExpr(e->args[0]);
        e->inferredType = TypeRef{"str", "", -1};
        return e->inferredType;
      }

      // Extern C / Rust / Zig / Go FFI function
      if (externs_.count(e->calleeName)) {
        const ExternFnDecl *ex = externs_[e->calleeName];
        for (auto &a : e->args)
          checkExpr(a);
        e->inferredType = ex->returnType;
        return e->inferredType;
      }

      // User-defined function
      if (functions_.count(e->calleeName)) {
        const FnDecl *fn = functions_[e->calleeName];
        for (auto &a : e->args)
          checkExpr(a);
        for (const auto &eff : fn->effects) {
          requireEffect(eff, e->span, "calling function '" + fn->name + "'");
        }
        e->inferredType = fn->returnType;
        return e->inferredType;
      }

      addError("E308", e->span, "Undefined function '" + e->calleeName + "'",
               "Define `fn " + e->calleeName +
                   "(...)` or check built-ins (print, dot, sum, to_str).");
      return TypeRef{"unknown", "", -1};
    }
    }
    return TypeRef{"unknown", "", -1};
  }
};

} // namespace aryanfar
