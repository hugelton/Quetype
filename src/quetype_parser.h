#ifndef QUEX_QUETYPE_PARSER_H
#define QUEX_QUETYPE_PARSER_H

#include <stdint.h>

enum TokenType {
  TOK_IDENTIFIER,
  TOK_NUMBER,
  TOK_DOT,
  TOK_EQUAL,
  TOK_PLUS,
  TOK_MINUS,
  TOK_MULT,
  TOK_DIV,
  TOK_MOD,
  TOK_PLUSPLUS,
  TOK_MINUSMINUS,
  TOK_COLON,
  TOK_EQEQ,
  TOK_NOTEQ,
  TOK_LT,
  TOK_GT,
  TOK_LTEQ,
  TOK_GTEQ,
  TOK_EOF,
  TOK_ERROR
};

struct Token {
  TokenType type;
  char text[16];
  int32_t numValue;
};

class QuetypeParser {
public:
  QuetypeParser();

  void tokenize(const char* input);
  bool parseCommand();
  bool isAssignment() const;
  bool isIncDec() const;
  bool isTRCommand() const;
  bool isPCommand() const;
  const char* getErrorMessage();

  int getTokenCount() const { return tokenCount; }
  const Token* getTokens() const { return tokens; }

private:
  Token tokens[16];
  int tokenCount;
  char errorMessage[64];

  bool isWhitespace(char c);
  bool isDigit(char c);
  bool isAlpha(char c);
  bool isOperator(char c);

  void addToken(TokenType type, const char* text, int32_t numValue);
  void setError(const char* msg);
};

#endif
