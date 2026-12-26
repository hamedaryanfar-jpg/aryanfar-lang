// Aryanfar Programming Language — Created by Hemed Aryanfar (2026-12-25)
#pragma once
#include "token.hpp"
#include <cctype>
#include <unordered_map>
#include <vector>

namespace aryanfar {

class Lexer {
public:
  explicit Lexer(const std::string &src) : src_(src) {}

  std::vector<Token> tokenize() {
    std::vector<Token> tokens;
    while (pos_ < src_.size()) {
      skipWhitespaceAndComments();
      if (pos_ >= src_.size())
        break;

      Span sp{line_, col_};
      char c = peek();

      if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
        tokens.push_back(lexIdentOrKeyword(sp));
      } else if (std::isdigit(static_cast<unsigned char>(c))) {
        tokens.push_back(lexNumber(sp));
      } else if (c == '"') {
        tokens.push_back(lexString(sp));
      } else {
        tokens.push_back(lexSymbol(sp));
      }
    }
    tokens.push_back(Token{TokenKind::Eof, "", Span{line_, col_}});
    return tokens;
  }

private:
  const std::string &src_;
  size_t pos_ = 0;
  int line_ = 1;
  int col_ = 1;

  char peek(size_t offset = 0) const {
    if (pos_ + offset >= src_.size())
      return '\0';
    return src_[pos_ + offset];
  }

  char advance() {
    char c = src_[pos_++];
    if (c == '\n') {
      line_++;
      col_ = 1;
    } else {
      col_++;
    }
    return c;
  }

  void skipWhitespaceAndComments() {
    while (pos_ < src_.size()) {
      char c = peek();
      if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
        advance();
      } else if (c == '/' && peek(1) == '/') {
        while (pos_ < src_.size() && peek() != '\n')
          advance();
      } else if (c == '#') {
        while (pos_ < src_.size() && peek() != '\n')
          advance();
      } else if (c == '/' && peek(1) == '*') {
        advance();
        advance();
        while (pos_ < src_.size() && !(peek() == '*' && peek(1) == '/')) {
          advance();
        }
        if (pos_ < src_.size()) {
          advance();
          advance();
        }
      } else {
        break;
      }
    }
  }

  Token lexIdentOrKeyword(Span sp) {
    std::string s;
    while (
        pos_ < src_.size() &&
        (std::isalnum(static_cast<unsigned char>(peek())) || peek() == '_')) {
      s.push_back(advance());
    }
    static const std::unordered_map<std::string, TokenKind> keywords = {
        {"schema", TokenKind::KwSchema}, {"model", TokenKind::KwModel},
        {"extern", TokenKind::KwExtern}, {"fn", TokenKind::KwFn},
        {"agent", TokenKind::KwAgent},   {"route", TokenKind::KwRoute},
        {"page", TokenKind::KwPage},     {"server", TokenKind::KwServer},
        {"let", TokenKind::KwLet},       {"return", TokenKind::KwReturn},
        {"if", TokenKind::KwIf},         {"else", TokenKind::KwElse},
        {"for", TokenKind::KwFor},       {"in", TokenKind::KwIn},
        {"while", TokenKind::KwWhile},   {"uses", TokenKind::KwUses},
        {"true", TokenKind::KwTrue},     {"false", TokenKind::KwFalse},
        {"tensor", TokenKind::KwTensor}, {"state", TokenKind::KwState},
        {"layout", TokenKind::KwLayout}, {"heading", TokenKind::KwHeading},
        {"text", TokenKind::KwText},     {"input", TokenKind::KwInput},
        {"button", TokenKind::KwButton}, {"card", TokenKind::KwCard},
        {"badge", TokenKind::KwBadge},
    };
    auto it = keywords.find(s);
    if (it != keywords.end()) {
      return Token{it->second, s, sp};
    }
    return Token{TokenKind::Ident, s, sp};
  }

  Token lexNumber(Span sp) {
    std::string s;
    bool isFloat = false;
    while (pos_ < src_.size() &&
           std::isdigit(static_cast<unsigned char>(peek()))) {
      s.push_back(advance());
    }
    if (peek() == '.' && std::isdigit(static_cast<unsigned char>(peek(1)))) {
      isFloat = true;
      s.push_back(advance());
      while (pos_ < src_.size() &&
             std::isdigit(static_cast<unsigned char>(peek()))) {
        s.push_back(advance());
      }
    }
    return Token{isFloat ? TokenKind::FloatLit : TokenKind::IntLit, s, sp};
  }

  Token lexString(Span sp) {
    advance(); // opening "
    std::string s;
    while (pos_ < src_.size() && peek() != '"') {
      char c = advance();
      if (c == '\\' && pos_ < src_.size()) {
        char next = advance();
        switch (next) {
        case 'n':
          s.push_back('\n');
          break;
        case 't':
          s.push_back('\t');
          break;
        case '"':
          s.push_back('"');
          break;
        case '\\':
          s.push_back('\\');
          break;
        default:
          s.push_back(next);
          break;
        }
      } else {
        s.push_back(c);
      }
    }
    if (peek() == '"')
      advance();
    return Token{TokenKind::StringLit, s, sp};
  }

  Token lexSymbol(Span sp) {
    char c = advance();
    switch (c) {
    case '(':
      return Token{TokenKind::LParen, "(", sp};
    case ')':
      return Token{TokenKind::RParen, ")", sp};
    case '{':
      return Token{TokenKind::LBrace, "{", sp};
    case '}':
      return Token{TokenKind::RBrace, "}", sp};
    case '[':
      return Token{TokenKind::LBracket, "[", sp};
    case ']':
      return Token{TokenKind::RBracket, "]", sp};
    case ':':
      return Token{TokenKind::Colon, ":", sp};
    case ',':
      return Token{TokenKind::Comma, ",", sp};
    case '+':
      return Token{TokenKind::Plus, "+", sp};
    case '*':
      return Token{TokenKind::Star, "*", sp};
    case '/':
      return Token{TokenKind::Slash, "/", sp};
    case '.':
      if (peek() == '.') {
        advance();
        return Token{TokenKind::DotDot, "..", sp};
      }
      return Token{TokenKind::Dot, ".", sp};
    case '-':
      if (peek() == '>') {
        advance();
        return Token{TokenKind::Arrow, "->", sp};
      }
      return Token{TokenKind::Minus, "-", sp};
    case '=':
      if (peek() == '=') {
        advance();
        return Token{TokenKind::Eq, "==", sp};
      }
      return Token{TokenKind::Assign, "=", sp};
    case '!':
      if (peek() == '=') {
        advance();
        return Token{TokenKind::Neq, "!=", sp};
      }
      return Token{TokenKind::Bang, "!", sp};
    case '<':
      if (peek() == '=') {
        advance();
        return Token{TokenKind::Lte, "<=", sp};
      }
      return Token{TokenKind::Lt, "<", sp};
    case '>':
      if (peek() == '=') {
        advance();
        return Token{TokenKind::Gte, ">=", sp};
      }
      return Token{TokenKind::Gt, ">", sp};
    case '&':
      if (peek() == '&') {
        advance();
        return Token{TokenKind::AndAnd, "&&", sp};
      }
      return Token{TokenKind::Invalid, "&", sp};
    case '|':
      if (peek() == '|') {
        advance();
        return Token{TokenKind::OrOr, "||", sp};
      }
      return Token{TokenKind::Invalid, "|", sp};
    default:
      return Token{TokenKind::Invalid, std::string(1, c), sp};
    }
  }
};

} // namespace aryanfar
