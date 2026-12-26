// Aryanfar Programming Language — Created by Hemed Aryanfar (2026-12-25)
#pragma once
#include <string>

namespace aryanfar {

enum class TokenKind {
    // End / Invalid
    Eof,
    Invalid,

    // Identifiers & Literals
    Ident,
    IntLit,
    FloatLit,
    StringLit,

    // Keywords
    KwSchema,
    KwModel,
    KwExtern,
    KwFn,
    KwAgent,
    KwRoute,
    KwPage,
    KwServer,
    KwLet,
    KwReturn,
    KwIf,
    KwElse,
    KwFor,
    KwIn,
    KwWhile,
    KwUses,
    KwTrue,
    KwFalse,
    KwTensor,
    KwState,
    KwLayout,
    KwHeading,
    KwText,
    KwInput,
    KwButton,
    KwCard,
    KwBadge,

    // Symbols & Operators
    LParen,     // (
    RParen,     // )
    LBrace,     // {
    RBrace,     // }
    LBracket,   // [
    RBracket,   // ]
    Colon,      // :
    Comma,      // ,
    Dot,        // .
    DotDot,     // ..
    Arrow,      // ->
    Assign,     // =
    Eq,         // ==
    Neq,        // !=
    Lt,         // <
    Lte,        // <=
    Gt,         // >
    Gte,        // >=
    Plus,       // +
    Minus,      // -
    Star,       // *
    Slash,      // /
    Bang,       // !
    AndAnd,     // &&
    OrOr        // ||
};

struct Span {
    int line = 1;
    int col = 1;
};

struct Token {
    TokenKind kind = TokenKind::Eof;
    std::string text;
    Span span;
};

inline std::string tokenKindName(TokenKind k) {
    switch (k) {
        case TokenKind::Eof: return "EOF";
        case TokenKind::Invalid: return "INVALID";
        case TokenKind::Ident: return "identifier";
        case TokenKind::IntLit: return "int literal";
        case TokenKind::FloatLit: return "float literal";
        case TokenKind::StringLit: return "string literal";
        case TokenKind::KwSchema: return "'schema'";
        case TokenKind::KwModel: return "'model'";
        case TokenKind::KwExtern: return "'extern'";
        case TokenKind::KwFn: return "'fn'";
        case TokenKind::KwAgent: return "'agent'";
        case TokenKind::KwRoute: return "'route'";
        case TokenKind::KwPage: return "'page'";
        case TokenKind::KwServer: return "'server'";
        case TokenKind::KwLet: return "'let'";
        case TokenKind::KwReturn: return "'return'";
        case TokenKind::KwIf: return "'if'";
        case TokenKind::KwElse: return "'else'";
        case TokenKind::KwFor: return "'for'";
        case TokenKind::KwIn: return "'in'";
        case TokenKind::KwWhile: return "'while'";
        case TokenKind::KwUses: return "'uses'";
        case TokenKind::KwTrue: return "'true'";
        case TokenKind::KwFalse: return "'false'";
        case TokenKind::KwTensor: return "'tensor'";
        case TokenKind::KwState: return "'state'";
        case TokenKind::KwLayout: return "'layout'";
        case TokenKind::KwHeading: return "'heading'";
        case TokenKind::KwText: return "'text'";
        case TokenKind::KwInput: return "'input'";
        case TokenKind::KwButton: return "'button'";
        case TokenKind::KwCard: return "'card'";
        case TokenKind::KwBadge: return "'badge'";
        case TokenKind::LParen: return "'('";
        case TokenKind::RParen: return "')'";
        case TokenKind::LBrace: return "'{'";
        case TokenKind::RBrace: return "'}'";
        case TokenKind::LBracket: return "'['";
        case TokenKind::RBracket: return "']'";
        case TokenKind::Colon: return "':'";
        case TokenKind::Comma: return "','";
        case TokenKind::Dot: return "'.'";
        case TokenKind::DotDot: return "'..'";
        case TokenKind::Arrow: return "'->'";
        case TokenKind::Assign: return "'='";
        case TokenKind::Eq: return "'=='";
        case TokenKind::Neq: return "'!='";
        case TokenKind::Lt: return "'<'";
        case TokenKind::Lte: return "'<='";
        case TokenKind::Gt: return "'>'";
        case TokenKind::Gte: return "'>='";
        case TokenKind::Plus: return "'+'";
        case TokenKind::Minus: return "'-'";
        case TokenKind::Star: return "'*'";
        case TokenKind::Slash: return "'/'";
        case TokenKind::Bang: return "'!'";
        case TokenKind::AndAnd: return "'&&'";
        case TokenKind::OrOr: return "'||'";
    }
    return "unknown";
}

} // namespace aryanfar
