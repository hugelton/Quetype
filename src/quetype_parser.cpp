#include "quetype_parser.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <ctype.h>

QuetypeParser::QuetypeParser() {
  tokenCount = 0;
  memset(errorMessage, 0, sizeof(errorMessage));
}

bool QuetypeParser::isWhitespace(char c) {
  return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

bool QuetypeParser::isDigit(char c) {
  return c >= '0' && c <= '9';
}

bool QuetypeParser::isAlpha(char c) {
  return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

bool QuetypeParser::isOperator(char c) {
  return c == '+' || c == '-' || c == '*' || c == '/' || c == '=' || c == '.' || c == ':';
}

void QuetypeParser::addToken(TokenType type, const char* text, int32_t numValue) {
  if (tokenCount >= 16) {
    setError("TOO MANY TOKENS");
    return;
  }

  tokens[tokenCount].type = type;
  strncpy(tokens[tokenCount].text, text, 15);
  tokens[tokenCount].text[15] = '\0';
  tokens[tokenCount].numValue = numValue;
  tokenCount++;
}

void QuetypeParser::setError(const char* msg) {
  strncpy(errorMessage, msg, 63);
  errorMessage[63] = '\0';
}

void QuetypeParser::tokenize(const char* input) {
  tokenCount = 0;
  memset(errorMessage, 0, sizeof(errorMessage));

  if (!input || strlen(input) == 0) {
    return;
  }

  int i = 0;
  int len = strlen(input);

  while (i < len) {
    // Skip whitespace
    while (i < len && isWhitespace(input[i])) {
      i++;
    }

    if (i >= len) break;

    char c = input[i];

    // Numbers (including negative)
    if (isDigit(c) || (c == '-' && i + 1 < len && isDigit(input[i + 1]))) {
      char numBuffer[16];
      int numLen = 0;

      if (c == '-') {
        numBuffer[numLen++] = c;
        i++;
      }

      while (i < len && isDigit(input[i]) && numLen < 15) {
        numBuffer[numLen++] = input[i];
        i++;
      }

      numBuffer[numLen] = '\0';
      int32_t value = atoi(numBuffer);
      addToken(TOK_NUMBER, numBuffer, value);
      continue;
    }

    // Identifiers (letters only, converted to uppercase)
    if (isAlpha(c)) {
      char idBuffer[16];
      int idLen = 0;

      while (i < len && (isAlpha(input[i]) || isDigit(input[i])) && idLen < 15) {
        char ch = input[i];
        if (ch >= 'a' && ch <= 'z') {
          ch = ch - 32; // Convert to uppercase
        }
        idBuffer[idLen++] = ch;
        i++;
      }

      idBuffer[idLen] = '\0';
      addToken(TOK_IDENTIFIER, idBuffer, 0);
      continue;
    }

    // Operators
    if (c == '.') {
      addToken(TOK_DOT, ".", 0);
      i++;
      continue;
    }

    if (c == '=') {
      // Check for ==
      if (i + 1 < len && input[i + 1] == '=') {
        addToken(TOK_EQEQ, "==", 0);
        i += 2;
      } else {
        addToken(TOK_EQUAL, "=", 0);
        i++;
      }
      continue;
    }

    if (c == '!') {
      // Check for !=
      if (i + 1 < len && input[i + 1] == '=') {
        addToken(TOK_NOTEQ, "!=", 0);
        i += 2;
      } else {
        // ! alone is not supported yet
        char unknownMsg[32];
        snprintf(unknownMsg, 32, "UNKNOWN CHAR: %c", c);
        setError(unknownMsg);
        addToken(TOK_ERROR, "?", 0);
        i++;
      }
      continue;
    }

    if (c == '<') {
      // Check for <=
      if (i + 1 < len && input[i + 1] == '=') {
        addToken(TOK_LTEQ, "<=", 0);
        i += 2;
      } else {
        addToken(TOK_LT, "<", 0);
        i++;
      }
      continue;
    }

    if (c == '>') {
      // Check for >=
      if (i + 1 < len && input[i + 1] == '=') {
        addToken(TOK_GTEQ, ">=", 0);
        i += 2;
      } else {
        addToken(TOK_GT, ">", 0);
        i++;
      }
      continue;
    }

    if (c == '+') {
      // Check for ++
      if (i + 1 < len && input[i + 1] == '+') {
        addToken(TOK_PLUSPLUS, "++", 0);
        i += 2;
      } else {
        addToken(TOK_PLUS, "+", 0);
        i++;
      }
      continue;
    }

    if (c == '-') {
      // Check for --
      if (i + 1 < len && input[i + 1] == '-') {
        addToken(TOK_MINUSMINUS, "--", 0);
        i += 2;
      } else {
        addToken(TOK_MINUS, "-", 0);
        i++;
      }
      continue;
    }

    if (c == '*') {
      addToken(TOK_MULT, "*", 0);
      i++;
      continue;
    }

    if (c == '/') {
      addToken(TOK_DIV, "/", 0);
      i++;
      continue;
    }

    if (c == '%') {
      addToken(TOK_MOD, "%", 0);
      i++;
      continue;
    }

    if (c == ':') {
      addToken(TOK_COLON, ":", 0);
      i++;
      continue;
    }

    // Unknown character
    char unknownMsg[32];
    snprintf(unknownMsg, 32, "UNKNOWN CHAR: %c", c);
    setError(unknownMsg);
    addToken(TOK_ERROR, "?", 0);
    i++;
  }

  addToken(TOK_EOF, "", 0);
}

bool QuetypeParser::isAssignment() const {
  // Pattern: IDENTIFIER = ...
  return tokenCount >= 3 &&
         tokens[0].type == TOK_IDENTIFIER &&
         tokens[1].type == TOK_EQUAL;
}

bool QuetypeParser::isIncDec() const {
  // Pattern: IDENTIFIER++ or IDENTIFIER--
  return tokenCount == 3 &&
         tokens[0].type == TOK_IDENTIFIER &&
         (tokens[1].type == TOK_PLUSPLUS || tokens[1].type == TOK_MINUSMINUS);
}

bool QuetypeParser::isTRCommand() const {
  // Pattern: TR.PULSE, TR.ON, TR.OFF, TR.TOG
  return tokenCount >= 3 &&
         tokens[0].type == TOK_IDENTIFIER &&
         strcmp(tokens[0].text, "TR") == 0 &&
         tokens[1].type == TOK_DOT;
}

bool QuetypeParser::isPCommand() const {
  // Pattern: P.L, P.I, P.GET, P.NEXT, P.RESET, P.ALL, P.LEN
  return tokenCount >= 3 &&
         tokens[0].type == TOK_IDENTIFIER &&
         strcmp(tokens[0].text, "P") == 0 &&
         tokens[1].type == TOK_DOT;
}

bool QuetypeParser::parseCommand() {
  if (tokenCount == 0) {
    return true; // Empty line is OK
  }

  // Check for basic command patterns
  if (tokens[0].type != TOK_IDENTIFIER) {
    setError("SYNTAX ERROR");
    return false;
  }

  const char* cmd = tokens[0].text;

  // TR commands (check before single letter variables)
  if (isTRCommand()) {
    if (tokenCount < 4) {
      setError("TR NEEDS ARG");
      return false;
    }
    return true;
  }

  // P commands (Pattern) (check before single letter variables)
  if (isPCommand()) {
    if (tokenCount < 3) {
      setError("P NEEDS CMD");
      return false;
    }
    return true;
  }

  // Single letter variable (A-Z)
  if (strlen(cmd) == 1 && cmd[0] >= 'A' && cmd[0] <= 'Z') {
    // Variable assignment or inc/dec
    if (isIncDec()) {
      return true; // A++, A--
    }
    if (isAssignment()) {
      return true; // A = ...
    }
    setError("SYNTAX ERROR");
    return false;
  }

  // IF, PROB, EVERY conditionals
  if (strcmp(cmd, "IF") == 0 || strcmp(cmd, "PROB") == 0 || strcmp(cmd, "EVERY") == 0) {
    // Check for colon
    bool hasColon = false;
    for (int i = 0; i < tokenCount; i++) {
      if (tokens[i].type == TOK_COLON) {
        hasColon = true;
        break;
      }
    }
    if (!hasColon) {
      setError("NO COLON");
      return false;
    }
    return true;
  }

  // RESET command
  if (strcmp(cmd, "RESET") == 0) {
    if (tokenCount != 2) {
      setError("RESET NO ARGS");
      return false;
    }
    return true;
  }

  // BPM command
  if (strcmp(cmd, "BPM") == 0) {
    if (tokenCount != 3) {
      setError("BPM NEEDS NUM");
      return false;
    }
    if (tokens[1].type != TOK_NUMBER) {
      setError("BPM NOT NUM");
      return false;
    }
    if (tokens[1].numValue < 20 || tokens[1].numValue > 300) {
      setError("BPM OUT RANGE");
      return false;
    }
    return true;
  }

  // PRINT command
  if (strcmp(cmd, "PRINT") == 0) {
    if (tokenCount != 3) {
      setError("PRINT NEEDS VAR");
      return false;
    }
    if (tokens[1].type != TOK_IDENTIFIER) {
      setError("PRINT NOT VAR");
      return false;
    }
    return true;
  }

  // EUCLID command
  if (strcmp(cmd, "EUCLID") == 0) {
    if (tokenCount != 4) {
      setError("EUCLID NEEDS 2");
      return false;
    }
    return true;
  }

  // Function keywords (RND, LFSR, DRUNK, WRAP, MIN, MAX)
  if (strcmp(cmd, "RND") == 0 || strcmp(cmd, "LFSR") == 0 ||
      strcmp(cmd, "DRUNK") == 0 || strcmp(cmd, "WRAP") == 0 ||
      strcmp(cmd, "MIN") == 0 || strcmp(cmd, "MAX") == 0) {
    // These are used in expressions, will be handled by evaluateExpression
    return true;
  }

  // Unknown command
  setError("UNKNOWN CMD");
  return false;
}

const char* QuetypeParser::getErrorMessage() {
  return errorMessage;
}
