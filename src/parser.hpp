// Aryanfar Programming Language — Created by Hemed Aryanfar (2026-12-25)
#pragma once
#include "ast.hpp"
#include "token.hpp"
#include <sstream>
#include <string>
#include <vector>

namespace aryanfar {

struct Diagnostic {
    std::string code;
    std::string severity; // "error" | "warning"
    Span span;
    std::string message;
    std::string hint;
};

class Parser {
public:
    explicit Parser(const std::vector<Token>& tokens) : tokens_(tokens) {}

    Program parseProgram() {
        Program prog;
        while (!check(TokenKind::Eof)) {
            if (check(TokenKind::KwServer)) {
                parseServer(prog);
            } else if (check(TokenKind::KwSchema) || check(TokenKind::KwModel)) {
                prog.schemas.push_back(parseSchema());
            } else if (check(TokenKind::KwAgent)) {
                prog.agents.push_back(parseAgent());
            } else if (check(TokenKind::KwExtern)) {
                prog.externs.push_back(parseExternFn());
            } else if (check(TokenKind::KwFn)) {
                prog.functions.push_back(parseFn());
            } else if (check(TokenKind::KwRoute)) {
                prog.routes.push_back(parseRoute());
            } else if (check(TokenKind::KwPage)) {
                prog.pages.push_back(parsePage());
            } else {
                addError("E100", peek().span,
                         "Unexpected top-level token " + tokenKindName(peek().kind) + " ('" + peek().text + "')",
                         "Top-level declarations must start with: schema, model, extern, fn, agent, route, page, or server.");
                advance();
            }
        }
        return prog;
    }

    const std::vector<Diagnostic>& diagnostics() const { return diags_; }

private:
    const std::vector<Token>& tokens_;
    size_t pos_ = 0;
    std::vector<Diagnostic> diags_;

    const Token& peek(size_t offset = 0) const {
        if (pos_ + offset >= tokens_.size()) return tokens_.back();
        return tokens_[pos_ + offset];
    }

    const Token& advance() {
        if (pos_ < tokens_.size()) return tokens_[pos_++];
        return tokens_.back();
    }

    bool check(TokenKind k) const { return peek().kind == k; }

    bool match(TokenKind k) {
        if (check(k)) { advance(); return true; }
        return false;
    }

    Token expect(TokenKind k, const std::string& code, const std::string& hint) {
        if (check(k)) return advance();
        addError(code, peek().span,
                 "Expected " + tokenKindName(k) + " but found " + tokenKindName(peek().kind) + " ('" + peek().text + "')",
                 hint);
        return Token{k, "", peek().span};
    }

    void addError(const std::string& code, Span sp, const std::string& msg, const std::string& hint) {
        diags_.push_back(Diagnostic{code, "error", sp, msg, hint});
    }

    void parseServer(Program& prog) {
        advance(); // server
        expect(TokenKind::LBrace, "E101", "Use 'server { port: 8080 }'");
        while (!check(TokenKind::RBrace) && !check(TokenKind::Eof)) {
            Token key = expect(TokenKind::Ident, "E102", "Expected server setting name like 'port'");
            expect(TokenKind::Colon, "E103", "Expected ':' after setting name");
            if (key.text == "port") {
                Token val = expect(TokenKind::IntLit, "E104", "Port must be an integer, e.g. 8080");
                if (!val.text.empty()) prog.serverPort = std::stoi(val.text);
            } else {
                advance();
            }
            match(TokenKind::Comma);
        }
        expect(TokenKind::RBrace, "E105", "Missing closing '}' for server block");
    }

    TypeRef parseType() {
        TypeRef tr;
        if (match(TokenKind::KwTensor)) {
            tr.name = "tensor";
            expect(TokenKind::Lt, "E110", "Tensor type syntax: tensor<f64, [N]>");
            Token elem = expect(TokenKind::Ident, "E111", "Expected element type like f64, f32, or i64");
            tr.elemType = elem.text;
            expect(TokenKind::Comma, "E112", "Expected ',' between tensor element type and shape");
            expect(TokenKind::LBracket, "E113", "Expected '[' for tensor shape, e.g. [3] or [2, 3]");
            Token dim1 = expect(TokenKind::IntLit, "E114", "Expected compile-time integer dimension");
            int d1 = !dim1.text.empty() ? std::stoi(dim1.text) : 0;
            if (match(TokenKind::Comma)) {
                Token dim2 = expect(TokenKind::IntLit, "E114", "Expected second compile-time integer dimension");
                int d2 = !dim2.text.empty() ? std::stoi(dim2.text) : 0;
                tr.tensorRows = d1;
                tr.tensorCols = d2;
                tr.tensorSize = d1 * d2;
            } else {
                tr.tensorSize = d1;
            }
            expect(TokenKind::RBracket, "E115", "Expected ']' after tensor dimension");
            expect(TokenKind::Gt, "E116", "Expected '>' to close tensor type");
            return tr;
        }
        Token id = expect(TokenKind::Ident, "E117", "Expected type name (i64, f64, str, bool, void, or schema name)");
        tr.name = id.text;
        return tr;
    }

    SchemaDecl parseSchema() {
        SchemaDecl s;
        Token kw = advance(); // schema or model
        s.span = kw.span;
        s.isModel = (kw.kind == TokenKind::KwModel);
        s.name = expect(TokenKind::Ident, "E120", "Expected schema/model name").text;
        expect(TokenKind::LBrace, "E121", "Expected '{' to start schema fields");
        while (!check(TokenKind::RBrace) && !check(TokenKind::Eof)) {
            FieldDecl f;
            f.span = peek().span;
            f.name = expect(TokenKind::Ident, "E122", "Expected field name").text;
            expect(TokenKind::Colon, "E123", "Expected ':' after field name");
            f.type = parseType();
            s.fields.push_back(f);
            match(TokenKind::Comma);
        }
        expect(TokenKind::RBrace, "E124", "Expected '}' to close schema");
        return s;
    }

    AgentDecl parseAgent() {
        AgentDecl a;
        a.span = advance().span; // agent
        a.name = expect(TokenKind::Ident, "E130", "Expected agent name").text;
        expect(TokenKind::LBrace, "E131", "Expected '{' to start agent definition");
        while (!check(TokenKind::RBrace) && !check(TokenKind::Eof)) {
            Token key = check(TokenKind::KwModel) ? advance()
                        : expect(TokenKind::Ident, "E132", "Expected agent property (model, system, output)");
            expect(TokenKind::Colon, "E133", "Expected ':' after property name");
            if (key.text == "model") {
                a.model = expect(TokenKind::StringLit, "E134", "Model must be a string literal").text;
            } else if (key.text == "system") {
                a.systemPrompt = expect(TokenKind::StringLit, "E135", "System prompt must be a string literal").text;
            } else if (key.text == "output") {
                a.outputSchema = expect(TokenKind::Ident, "E136", "Output must be a schema name or 'str'").text;
            } else {
                addError("E137", key.span, "Unknown agent property '" + key.text + "'",
                         "Supported agent properties are: model, system, output.");
                advance();
            }
            match(TokenKind::Comma);
        }
        expect(TokenKind::RBrace, "E138", "Expected '}' to close agent");
        return a;
    }

    std::vector<std::string> parseEffects() {
        std::vector<std::string> effs;
        if (match(TokenKind::KwUses)) {
            expect(TokenKind::LBracket, "E140", "Use 'uses [io, ai, net, gpu, fs]'");
            while (!check(TokenKind::RBracket) && !check(TokenKind::Eof)) {
                effs.push_back(expect(TokenKind::Ident, "E141", "Expected effect name").text);
                if (!match(TokenKind::Comma)) break;
            }
            expect(TokenKind::RBracket, "E142", "Expected ']' after effects list");
        }
        return effs;
    }

    ExternFnDecl parseExternFn() {
        ExternFnDecl ex;
        ex.span = advance().span; // extern
        if (check(TokenKind::Ident)) {
            ex.abi = advance().text; // e.g. c
        }
        if (check(TokenKind::StringLit)) {
            ex.libName = advance().text; // optional: "libz"
        }
        expect(TokenKind::KwFn, "E144", "Expected 'fn' in extern declaration: extern c [\"lib\"] fn name(...) -> Type");
        ex.name = expect(TokenKind::Ident, "E145", "Expected extern function name").text;
        expect(TokenKind::LParen, "E146", "Expected '(' after extern function name");
        while (!check(TokenKind::RParen) && !check(TokenKind::Eof)) {
            ParamDecl p;
            p.span = peek().span;
            p.name = expect(TokenKind::Ident, "E147", "Expected parameter name").text;
            expect(TokenKind::Colon, "E148", "Expected ':' after parameter name");
            p.type = parseType();
            ex.params.push_back(p);
            if (!match(TokenKind::Comma)) break;
        }
        expect(TokenKind::RParen, "E149", "Expected ')' after parameters");
        if (match(TokenKind::Arrow)) {
            ex.returnType = parseType();
        }
        return ex;
    }

    FnDecl parseFn() {
        FnDecl f;
        f.span = advance().span; // fn
        f.name = expect(TokenKind::Ident, "E145", "Expected function name").text;
        expect(TokenKind::LParen, "E146", "Expected '(' after function name");
        while (!check(TokenKind::RParen) && !check(TokenKind::Eof)) {
            ParamDecl p;
            p.span = peek().span;
            p.name = expect(TokenKind::Ident, "E147", "Expected parameter name").text;
            expect(TokenKind::Colon, "E148", "Expected ':' after parameter name");
            p.type = parseType();
            f.params.push_back(p);
            if (!match(TokenKind::Comma)) break;
        }
        expect(TokenKind::RParen, "E149", "Expected ')' after parameters");
        if (match(TokenKind::Arrow)) {
            f.returnType = parseType();
        }
        f.effects = parseEffects();
        f.body = parseBlock();
        return f;
    }

    RouteDecl parseRoute() {
        RouteDecl r;
        r.span = advance().span; // route
        r.method = expect(TokenKind::Ident, "E150", "Expected HTTP method: GET or POST").text;
        r.path = expect(TokenKind::StringLit, "E151", "Expected route path string, e.g. \"/api/ask\"").text;
        if (match(TokenKind::LParen)) {
            if (!check(TokenKind::RParen)) {
                r.hasParam = true;
                r.param.span = peek().span;
                r.param.name = expect(TokenKind::Ident, "E152", "Expected request parameter name").text;
                expect(TokenKind::Colon, "E153", "Expected ':' after parameter name");
                r.param.type = parseType();
            }
            expect(TokenKind::RParen, "E154", "Expected ')' after route parameter");
        }
        if (match(TokenKind::Arrow)) {
            r.returnType = parseType();
        }
        r.effects = parseEffects();
        r.body = parseBlock();
        return r;
    }

    PageDecl parsePage() {
        PageDecl p;
        p.span = advance().span; // page
        p.path = expect(TokenKind::StringLit, "E160", "Expected page path string, e.g. \"/\"").text;
        expect(TokenKind::LBrace, "E161", "Expected '{' to start page definition");
        while (!check(TokenKind::RBrace) && !check(TokenKind::Eof)) {
            if (check(TokenKind::Ident) && peek().text == "title") {
                advance();
                expect(TokenKind::Colon, "E162", "Expected ':' after title");
                p.title = expect(TokenKind::StringLit, "E163", "Expected page title string").text;
            } else if (check(TokenKind::KwState)) {
                StateDecl st;
                st.span = advance().span;
                st.name = expect(TokenKind::Ident, "E164", "Expected state variable name").text;
                expect(TokenKind::Colon, "E165", "Expected ':' after state name");
                st.type = parseType();
                expect(TokenKind::Assign, "E166", "Expected '=' for state default value");
                Token def = advance();
                st.defaultLiteral = def.text;
                p.states.push_back(st);
            } else {
                p.uiNodes.push_back(parseUiNode());
            }
        }
        expect(TokenKind::RBrace, "E169", "Expected '}' to close page");
        return p;
    }

    std::shared_ptr<UiNode> parseUiNode() {
        auto node = std::make_shared<UiNode>();
        node->span = peek().span;

        if (match(TokenKind::KwLayout)) {
            node->kind = UiNode::Kind::Layout;
            node->direction = expect(TokenKind::Ident, "E170", "Expected layout direction: column or row").text;
            expect(TokenKind::LBrace, "E171", "Expected '{' after layout direction");
            while (!check(TokenKind::RBrace) && !check(TokenKind::Eof)) {
                node->children.push_back(parseUiNode());
            }
            expect(TokenKind::RBrace, "E172", "Expected '}' to close layout");
        } else if (match(TokenKind::KwCard)) {
            node->kind = UiNode::Kind::Card;
            expect(TokenKind::LBrace, "E173", "Expected '{' after card");
            while (!check(TokenKind::RBrace) && !check(TokenKind::Eof)) {
                node->children.push_back(parseUiNode());
            }
            expect(TokenKind::RBrace, "E174", "Expected '}' to close card");
        } else if (match(TokenKind::KwHeading)) {
            node->kind = UiNode::Kind::Heading;
            if (check(TokenKind::StringLit)) {
                node->text = advance().text;
            } else {
                node->isStateRef = true;
                node->text = expect(TokenKind::Ident, "E175", "Expected heading string or state variable").text;
            }
        } else if (match(TokenKind::KwText)) {
            node->kind = UiNode::Kind::Text;
            if (check(TokenKind::StringLit)) {
                node->text = advance().text;
            } else {
                node->isStateRef = true;
                node->text = expect(TokenKind::Ident, "E176", "Expected text string or state variable").text;
            }
        } else if (match(TokenKind::KwBadge)) {
            node->kind = UiNode::Kind::Badge;
            node->text = expect(TokenKind::StringLit, "E177", "Expected badge string").text;
        } else if (match(TokenKind::KwInput)) {
            node->kind = UiNode::Kind::Input;
            while (check(TokenKind::Ident)) {
                std::string prop = advance().text;
                expect(TokenKind::Colon, "E178", "Expected ':' after input property");
                if (prop == "bind") {
                    node->bindState = expect(TokenKind::Ident, "E179", "Expected state variable name for bind").text;
                } else if (prop == "placeholder") {
                    node->placeholder = expect(TokenKind::StringLit, "E180", "Expected placeholder string").text;
                } else {
                    advance();
                }
            }
        } else if (match(TokenKind::KwButton)) {
            node->kind = UiNode::Kind::Button;
            node->text = expect(TokenKind::StringLit, "E181", "Expected button label string").text;
            while (check(TokenKind::Ident)) {
                std::string prop = advance().text;
                expect(TokenKind::Colon, "E182", "Expected ':' after button property");
                if (prop == "on_click") {
                    node->apiMethod = expect(TokenKind::Ident, "E183", "Expected HTTP method (POST or GET)").text;
                    node->apiPath = expect(TokenKind::StringLit, "E184", "Expected API route path").text;
                } else if (prop == "body") {
                    expect(TokenKind::LBrace, "E185", "Expected '{' for request body mapping");
                    while (!check(TokenKind::RBrace) && !check(TokenKind::Eof)) {
                        std::string k = expect(TokenKind::Ident, "E186", "Expected JSON field key").text;
                        expect(TokenKind::Colon, "E187", "Expected ':'");
                        std::string v = expect(TokenKind::Ident, "E188", "Expected state variable name").text;
                        node->bodyFields.push_back({k, v});
                        match(TokenKind::Comma);
                    }
                    expect(TokenKind::RBrace, "E189", "Expected '}' to close body");
                } else {
                    advance();
                }
            }
            if (match(TokenKind::Arrow)) {
                node->targetState = expect(TokenKind::Ident, "E190", "Expected target state variable after '->'").text;
            }
        } else {
            addError("E191", peek().span, "Unexpected UI element '" + peek().text + "'",
                     "Valid UI elements: layout, card, heading, text, badge, input, button.");
            advance();
        }
        return node;
    }

    std::vector<std::shared_ptr<Stmt>> parseBlock() {
        std::vector<std::shared_ptr<Stmt>> stmts;
        expect(TokenKind::LBrace, "E200", "Expected '{' to start block");
        while (!check(TokenKind::RBrace) && !check(TokenKind::Eof)) {
            stmts.push_back(parseStmt());
        }
        expect(TokenKind::RBrace, "E201", "Expected '}' to close block");
        return stmts;
    }

    std::shared_ptr<Stmt> parseStmt() {
        auto st = std::make_shared<Stmt>();
        st->span = peek().span;

        if (match(TokenKind::KwLet)) {
            st->kind = Stmt::Kind::Let;
            st->varName = expect(TokenKind::Ident, "E202", "Expected variable name after 'let'").text;
            if (match(TokenKind::Colon)) {
                st->hasExplicitType = true;
                st->varType = parseType();
            }
            expect(TokenKind::Assign, "E203", "Expected '=' in let binding");
            st->expr = parseExpr(true);
            return st;
        }
        if (match(TokenKind::KwReturn)) {
            st->kind = Stmt::Kind::Return;
            if (!check(TokenKind::RBrace) && !check(TokenKind::Eof)) {
                st->expr = parseExpr(true);
            }
            return st;
        }
        if (match(TokenKind::KwIf)) {
            st->kind = Stmt::Kind::If;
            st->expr = parseExpr(false);
            st->thenBody = parseBlock();
            if (match(TokenKind::KwElse)) {
                st->elseBody = parseBlock();
            }
            return st;
        }
        if (match(TokenKind::KwFor)) {
            st->kind = Stmt::Kind::ForRange;
            st->varName = expect(TokenKind::Ident, "E204", "Expected loop variable name").text;
            expect(TokenKind::KwIn, "E205", "Expected 'in' in for loop, e.g. for i in 0..10");
            st->expr = parseExpr(false);
            expect(TokenKind::DotDot, "E206", "Expected '..' range operator in for loop");
            st->rangeEnd = parseExpr(false);
            st->thenBody = parseBlock();
            return st;
        }
        if (match(TokenKind::KwWhile)) {
            st->kind = Stmt::Kind::While;
            st->expr = parseExpr(false);
            st->thenBody = parseBlock();
            return st;
        }

        // Indexed assignment: ident[idx] = expr
        if (check(TokenKind::Ident) && peek(1).kind == TokenKind::LBracket) {
            size_t saved = pos_;
            Token id = advance();
            advance(); // [
            auto idxE = parseExpr(true);
            if (match(TokenKind::RBracket) && match(TokenKind::Assign)) {
                st->kind = Stmt::Kind::IndexAssign;
                st->varName = id.text;
                st->indexExpr = idxE;
                st->expr = parseExpr(true);
                return st;
            }
            pos_ = saved; // backtrack if not an indexed assignment
        }

        // Assignment: ident = expr
        if (check(TokenKind::Ident) && peek(1).kind == TokenKind::Assign) {
            st->kind = Stmt::Kind::Assign;
            st->varName = advance().text;
            advance(); // =
            st->expr = parseExpr(true);
            return st;
        }

        st->kind = Stmt::Kind::ExprStmt;
        st->expr = parseExpr(true);
        return st;
    }

    std::shared_ptr<Expr> parseExpr(bool allowStructLit) { return parseOr(allowStructLit); }

    std::shared_ptr<Expr> parseOr(bool allowStructLit) {
        auto lhs = parseAnd(allowStructLit);
        while (match(TokenKind::OrOr)) {
            auto e = std::make_shared<Expr>();
            e->kind = Expr::Kind::Binary;
            e->op = "||";
            e->span = lhs->span;
            e->left = lhs;
            e->right = parseAnd(allowStructLit);
            lhs = e;
        }
        return lhs;
    }

    std::shared_ptr<Expr> parseAnd(bool allowStructLit) {
        auto lhs = parseEquality(allowStructLit);
        while (match(TokenKind::AndAnd)) {
            auto e = std::make_shared<Expr>();
            e->kind = Expr::Kind::Binary;
            e->op = "&&";
            e->span = lhs->span;
            e->left = lhs;
            e->right = parseEquality(allowStructLit);
            lhs = e;
        }
        return lhs;
    }

    std::shared_ptr<Expr> parseEquality(bool allowStructLit) {
        auto lhs = parseComparison(allowStructLit);
        while (check(TokenKind::Eq) || check(TokenKind::Neq)) {
            Token op = advance();
            auto e = std::make_shared<Expr>();
            e->kind = Expr::Kind::Binary;
            e->op = op.text;
            e->span = op.span;
            e->left = lhs;
            e->right = parseComparison(allowStructLit);
            lhs = e;
        }
        return lhs;
    }

    std::shared_ptr<Expr> parseComparison(bool allowStructLit) {
        auto lhs = parseAdd(allowStructLit);
        while (check(TokenKind::Lt) || check(TokenKind::Lte) || check(TokenKind::Gt) || check(TokenKind::Gte)) {
            Token op = advance();
            auto e = std::make_shared<Expr>();
            e->kind = Expr::Kind::Binary;
            e->op = op.text;
            e->span = op.span;
            e->left = lhs;
            e->right = parseAdd(allowStructLit);
            lhs = e;
        }
        return lhs;
    }

    std::shared_ptr<Expr> parseAdd(bool allowStructLit) {
        auto lhs = parseMul(allowStructLit);
        while (check(TokenKind::Plus) || check(TokenKind::Minus)) {
            Token op = advance();
            auto e = std::make_shared<Expr>();
            e->kind = Expr::Kind::Binary;
            e->op = op.text;
            e->span = op.span;
            e->left = lhs;
            e->right = parseMul(allowStructLit);
            lhs = e;
        }
        return lhs;
    }

    std::shared_ptr<Expr> parseMul(bool allowStructLit) {
        auto lhs = parseUnary(allowStructLit);
        while (check(TokenKind::Star) || check(TokenKind::Slash)) {
            Token op = advance();
            auto e = std::make_shared<Expr>();
            e->kind = Expr::Kind::Binary;
            e->op = op.text;
            e->span = op.span;
            e->left = lhs;
            e->right = parseUnary(allowStructLit);
            lhs = e;
        }
        return lhs;
    }

    std::shared_ptr<Expr> parseUnary(bool allowStructLit) {
        if (check(TokenKind::Minus) || check(TokenKind::Bang)) {
            Token op = advance();
            auto e = std::make_shared<Expr>();
            e->kind = Expr::Kind::Unary;
            e->op = op.text;
            e->span = op.span;
            e->left = parseUnary(allowStructLit);
            return e;
        }
        return parsePostfix(allowStructLit);
    }

    std::shared_ptr<Expr> parsePostfix(bool allowStructLit) {
        auto expr = parsePrimary(allowStructLit);
        while (true) {
            if (match(TokenKind::Dot)) {
                Token mem = expect(TokenKind::Ident, "E210", "Expected field or method name after '.'");
                if (match(TokenKind::LParen)) {
                    auto call = std::make_shared<Expr>();
                    call->kind = Expr::Kind::Call;
                    call->span = mem.span;
                    call->calleeObj = expr;
                    call->calleeName = mem.text;
                    while (!check(TokenKind::RParen) && !check(TokenKind::Eof)) {
                        call->args.push_back(parseExpr(true));
                        if (!match(TokenKind::Comma)) break;
                    }
                    expect(TokenKind::RParen, "E211", "Expected ')' after method arguments");
                    expr = call;
                } else {
                    auto m = std::make_shared<Expr>();
                    m->kind = Expr::Kind::Member;
                    m->span = mem.span;
                    m->left = expr;
                    m->strVal = mem.text;
                    expr = m;
                }
            } else if (match(TokenKind::LBracket)) {
                auto idx = std::make_shared<Expr>();
                idx->kind = Expr::Kind::Index;
                idx->span = expr->span;
                idx->left = expr;
                idx->right = parseExpr(true);
                expect(TokenKind::RBracket, "E212", "Expected ']' after index");
                expr = idx;
            } else {
                break;
            }
        }
        return expr;
    }

    std::shared_ptr<Expr> parsePrimary(bool allowStructLit) {
        Token t = peek();
        if (match(TokenKind::IntLit)) {
            auto e = std::make_shared<Expr>();
            e->kind = Expr::Kind::IntLit;
            e->span = t.span;
            e->intVal = std::stoll(t.text);
            return e;
        }
        if (match(TokenKind::FloatLit)) {
            auto e = std::make_shared<Expr>();
            e->kind = Expr::Kind::FloatLit;
            e->span = t.span;
            e->floatVal = std::stod(t.text);
            return e;
        }
        if (match(TokenKind::StringLit)) {
            auto e = std::make_shared<Expr>();
            e->kind = Expr::Kind::StringLit;
            e->span = t.span;
            e->strVal = t.text;
            return e;
        }
        if (match(TokenKind::KwTrue) || match(TokenKind::KwFalse)) {
            auto e = std::make_shared<Expr>();
            e->kind = Expr::Kind::BoolLit;
            e->span = t.span;
            e->boolVal = (t.kind == TokenKind::KwTrue);
            return e;
        }
        if (match(TokenKind::LParen)) {
            auto inner = parseExpr(true);
            expect(TokenKind::RParen, "E213", "Expected ')' after grouped expression");
            return inner;
        }
        if (match(TokenKind::LBracket)) {
            auto e = std::make_shared<Expr>();
            e->kind = Expr::Kind::TensorLit;
            e->span = t.span;
            while (!check(TokenKind::RBracket) && !check(TokenKind::Eof)) {
                e->args.push_back(parseExpr(true));
                if (!match(TokenKind::Comma)) break;
            }
            expect(TokenKind::RBracket, "E214", "Expected ']' to close tensor literal");
            return e;
        }
        if (match(TokenKind::Ident)) {
            // Function call
            if (match(TokenKind::LParen)) {
                auto call = std::make_shared<Expr>();
                call->kind = Expr::Kind::Call;
                call->span = t.span;
                call->calleeName = t.text;
                while (!check(TokenKind::RParen) && !check(TokenKind::Eof)) {
                    call->args.push_back(parseExpr(true));
                    if (!match(TokenKind::Comma)) break;
                }
                expect(TokenKind::RParen, "E215", "Expected ')' after function arguments");
                return call;
            }
            // Schema literal: SchemaName { field: expr, ... }
            if (allowStructLit && check(TokenKind::LBrace)) {
                advance(); // {
                auto lit = std::make_shared<Expr>();
                lit->kind = Expr::Kind::SchemaLit;
                lit->span = t.span;
                lit->calleeName = t.text;
                while (!check(TokenKind::RBrace) && !check(TokenKind::Eof)) {
                    std::string fn = expect(TokenKind::Ident, "E216", "Expected schema field name").text;
                    expect(TokenKind::Colon, "E217", "Expected ':' after field name");
                    auto fv = parseExpr(true);
                    lit->fields.push_back({fn, fv});
                    match(TokenKind::Comma);
                }
                expect(TokenKind::RBrace, "E218", "Expected '}' to close schema literal");
                return lit;
            }
            auto id = std::make_shared<Expr>();
            id->kind = Expr::Kind::Ident;
            id->span = t.span;
            id->strVal = t.text;
            return id;
        }

        addError("E219", t.span, "Unexpected token in expression: " + tokenKindName(t.kind),
                 "Expected a literal, variable, tensor [...], or function call.");
        advance();
        auto dummy = std::make_shared<Expr>();
        dummy->kind = Expr::Kind::IntLit;
        dummy->span = t.span;
        return dummy;
    }
};

} // namespace aryanfar
