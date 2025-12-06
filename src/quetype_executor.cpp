#include "quetype_executor.h"
#include "app_system.h"
#include <string.h>
#include <stdio.h>

extern ParameterGroup globalGroups[1];
extern bool gateStates[4];

QuetypeExecutor::QuetypeExecutor() {
  memset(variables, 0, sizeof(variables));
  memset(outputMessage, 0, sizeof(outputMessage));

  // Initialize pattern system
  memset(patterns, 0, sizeof(patterns));
  currentPattern = 0;
  for (int i = 0; i < 8; i++) {
    patternStep[i] = 0;
    patternLength[i] = 64; // Default length
  }

  // Initialize tick counter
  tickCounter = 0;

  // Initialize LFSR with seed
  lfsr_state = 0xACE1u;  // Non-zero seed
}

int QuetypeExecutor::getVarIndex(char c) {
  if (c >= 'A' && c <= 'Z') return c - 'A';
  if (c >= 'a' && c <= 'z') return c - 'a';
  return -1;
}

int32_t QuetypeExecutor::getVariable(char name) {
  int idx = getVarIndex(name);
  if (idx < 0 || idx >= 26) return 0;
  return variables[idx];
}

void QuetypeExecutor::setVariable(char name, int32_t value) {
  int idx = getVarIndex(name);
  if (idx >= 0 && idx < 26) {
    variables[idx] = value;
  }
}

void QuetypeExecutor::setOutput(const char* msg) {
  strncpy(outputMessage, msg, 127);
  outputMessage[127] = '\0';
}

void QuetypeExecutor::clearOutput() {
  memset(outputMessage, 0, sizeof(outputMessage));
}

const char* QuetypeExecutor::getOutputMessage() {
  return outputMessage;
}

void QuetypeExecutor::reset() {
  memset(variables, 0, sizeof(variables));
  clearOutput();
  setOutput("RESET OK");
}

bool QuetypeExecutor::executeReset() {
  reset();
  return true;
}

bool QuetypeExecutor::executeBPM(int32_t bpm) {
  if (bpm < 20 || bpm > 300) {
    setOutput("BPM OUT RANGE");
    return false;
  }

  // Update global BPM parameter
  globalGroups[0].params[0].value = bpm;

  char msg[32];
  snprintf(msg, 32, "BPM %d", (int)bpm);
  setOutput(msg);
  return true;
}

bool QuetypeExecutor::executePrint(const char* varName) {
  if (!varName || strlen(varName) == 0) {
    setOutput("NO VAR NAME");
    return false;
  }

  char varChar = varName[0];
  int idx = getVarIndex(varChar);

  if (idx < 0) {
    setOutput("INVALID VAR");
    return false;
  }

  int32_t value = variables[idx];
  char msg[32];
  snprintf(msg, 32, "%c: %d", varChar, (int)value);
  setOutput(msg);
  return true;
}

int32_t QuetypeExecutor::evaluateExpression(const Token* tokens, int start, int end) {
  // Expression evaluator with function support
  // Handles: number, variable, +, -, *, /, %, functions

  if (start >= end) return 0;

  int32_t result = 0;
  TokenType op = TOK_PLUS; // Start with addition

  for (int i = start; i < end; i++) {
    int32_t value = 0;

    if (tokens[i].type == TOK_NUMBER) {
      value = tokens[i].numValue;
    } else if (tokens[i].type == TOK_IDENTIFIER) {
      const char* id = tokens[i].text;

      // Check for function calls
      if (strcmp(id, "RND") == 0) {
        // RND <max> - random 0 to max-1
        if (i + 1 < end && tokens[i + 1].type == TOK_NUMBER) {
          value = randomRange(tokens[i + 1].numValue);
          i++; // Skip argument
        }
      } else if (strcmp(id, "LFSR") == 0) {
        // LFSR - pseudo-random
        value = lfsr();
      } else if (strcmp(id, "DRUNK") == 0) {
        // DRUNK <current> <min> <max>
        if (i + 3 < end) {
          int32_t curr = evaluateExpression(tokens, i + 1, i + 2);
          int32_t minVal = evaluateExpression(tokens, i + 2, i + 3);
          int32_t maxVal = evaluateExpression(tokens, i + 3, i + 4);
          value = drunk(curr, minVal, maxVal);
          i += 3; // Skip arguments
        }
      } else if (strcmp(id, "WRAP") == 0) {
        // WRAP <value> <min> <max>
        if (i + 3 < end) {
          int32_t val = evaluateExpression(tokens, i + 1, i + 2);
          int32_t minVal = evaluateExpression(tokens, i + 2, i + 3);
          int32_t maxVal = evaluateExpression(tokens, i + 3, i + 4);
          value = wrap(val, minVal, maxVal);
          i += 3; // Skip arguments
        }
      } else if (strcmp(id, "MIN") == 0) {
        // MIN <a> <b>
        if (i + 2 < end) {
          int32_t a = evaluateExpression(tokens, i + 1, i + 2);
          int32_t b = evaluateExpression(tokens, i + 2, i + 3);
          value = min(a, b);
          i += 2; // Skip arguments
        }
      } else if (strcmp(id, "MAX") == 0) {
        // MAX <a> <b>
        if (i + 2 < end) {
          int32_t a = evaluateExpression(tokens, i + 1, i + 2);
          int32_t b = evaluateExpression(tokens, i + 2, i + 3);
          value = max(a, b);
          i += 2; // Skip arguments
        }
      } else if (strlen(id) == 1) {
        // Variable reference
        int idx = getVarIndex(id[0]);
        if (idx >= 0) {
          value = variables[idx];
        }
      }
    } else if (tokens[i].type == TOK_PLUS || tokens[i].type == TOK_MINUS ||
               tokens[i].type == TOK_MULT || tokens[i].type == TOK_DIV ||
               tokens[i].type == TOK_MOD) {
      op = tokens[i].type;
      continue;
    } else if (tokens[i].type == TOK_EOF) {
      break;
    }

    // Apply operation
    if (i == start) {
      result = value;
    } else {
      switch (op) {
        case TOK_PLUS:  result += value; break;
        case TOK_MINUS: result -= value; break;
        case TOK_MULT:  result *= value; break;
        case TOK_DIV:
          if (value != 0) result /= value;
          else setOutput("DIV BY ZERO");
          break;
        case TOK_MOD:
          if (value != 0) result %= value;
          else setOutput("MOD BY ZERO");
          break;
        default: break;
      }
      op = TOK_PLUS;
    }
  }

  return result;
}

bool QuetypeExecutor::executeAssignment(const QuetypeParser& parser) {
  // Pattern: A = <expression>
  const Token* tokens = parser.getTokens();
  int tokenCount = parser.getTokenCount();

  if (tokenCount < 3) {
    setOutput("SYNTAX ERROR");
    return false;
  }

  char varChar = tokens[0].text[0];
  int idx = getVarIndex(varChar);

  if (idx < 0) {
    setOutput("INVALID VAR");
    return false;
  }

  // Evaluate expression from token[2] onwards
  int32_t value = evaluateExpression(tokens, 2, tokenCount);
  variables[idx] = value;

  char msg[32];
  snprintf(msg, 32, "%c = %d", varChar, (int)value);
  setOutput(msg);
  return true;
}

bool QuetypeExecutor::executeIncDec(const QuetypeParser& parser) {
  // Pattern: A++ or A--
  const Token* tokens = parser.getTokens();

  char varChar = tokens[0].text[0];
  int idx = getVarIndex(varChar);

  if (idx < 0) {
    setOutput("INVALID VAR");
    return false;
  }

  if (tokens[1].type == TOK_PLUSPLUS) {
    variables[idx]++;
  } else if (tokens[1].type == TOK_MINUSMINUS) {
    variables[idx]--;
  }

  char msg[32];
  snprintf(msg, 32, "%c = %d", varChar, (int)variables[idx]);
  setOutput(msg);
  return true;
}

bool QuetypeExecutor::executeTR(const QuetypeParser& parser) {
  // Pattern: TR.PULSE <channel>, TR.ON <channel>, TR.OFF <channel>, TR.TOG <channel>
  const Token* tokens = parser.getTokens();
  int tokenCount = parser.getTokenCount();

  if (tokenCount < 4) {
    setOutput("TR NEEDS ARG");
    return false;
  }

  const char* cmd = tokens[2].text;  // PULSE, ON, OFF, TOG

  // Get channel (can be number 1-4 or letter A-D, or variable)
  int32_t channel = -1;

  if (tokens[3].type == TOK_NUMBER) {
    channel = tokens[3].numValue - 1; // Convert 1-4 to 0-3
  } else if (tokens[3].type == TOK_IDENTIFIER) {
    char ch = tokens[3].text[0];
    if (ch >= 'A' && ch <= 'D') {
      channel = ch - 'A'; // A=0, B=1, C=2, D=3
    } else if (ch >= '1' && ch <= '4') {
      channel = ch - '1'; // 1=0, 2=1, 3=2, 4=3
    } else {
      // Variable reference
      int idx = getVarIndex(ch);
      if (idx >= 0) {
        channel = variables[idx];
        if (channel >= 1 && channel <= 4) {
          channel--; // Convert 1-4 to 0-3
        }
      }
    }
  }

  if (channel < 0 || channel > 3) {
    setOutput("BAD CHANNEL");
    return false;
  }

  // Execute TR command
  char msg[32];
  if (strcmp(cmd, "PULSE") == 0) {
    gateStates[channel] = true;
    snprintf(msg, 32, "TR.PULSE %d", (int)(channel + 1));
  } else if (strcmp(cmd, "ON") == 0) {
    gateStates[channel] = true;
    snprintf(msg, 32, "TR.ON %d", (int)(channel + 1));
  } else if (strcmp(cmd, "OFF") == 0) {
    gateStates[channel] = false;
    snprintf(msg, 32, "TR.OFF %d", (int)(channel + 1));
  } else if (strcmp(cmd, "TOG") == 0) {
    gateStates[channel] = !gateStates[channel];
    snprintf(msg, 32, "TR.TOG %d", (int)(channel + 1));
  } else {
    setOutput("UNKNOWN TR CMD");
    return false;
  }

  setOutput(msg);
  return true;
}

bool QuetypeExecutor::executePattern(const QuetypeParser& parser) {
  // Pattern: P.L, P.I, P.GET, P.NEXT, P.RESET, P.ALL, P.LEN
  const Token* tokens = parser.getTokens();
  int tokenCount = parser.getTokenCount();

  if (tokenCount < 3) {
    setOutput("P NEEDS CMD");
    return false;
  }

  const char* cmd = tokens[2].text;  // L, I, GET, NEXT, RESET, ALL, LEN
  char msg[32];

  // P.L <n> - Select pattern
  if (strcmp(cmd, "L") == 0) {
    if (tokenCount < 4 || tokens[3].type != TOK_NUMBER) {
      setOutput("P.L NEEDS NUM");
      return false;
    }
    int32_t ptn = tokens[3].numValue;
    if (ptn < 0 || ptn > 7) {
      setOutput("P OUT RANGE");
      return false;
    }
    currentPattern = ptn;
    snprintf(msg, 32, "P.L %d", (int)ptn);
    setOutput(msg);
    return true;
  }

  // P.I <v> - Write value to current step
  if (strcmp(cmd, "I") == 0) {
    if (tokenCount < 4) {
      setOutput("P.I NEEDS VAL");
      return false;
    }
    int32_t value = 0;
    if (tokens[3].type == TOK_NUMBER) {
      value = tokens[3].numValue;
    } else if (tokens[3].type == TOK_IDENTIFIER && strlen(tokens[3].text) == 1) {
      int idx = getVarIndex(tokens[3].text[0]);
      if (idx >= 0) value = variables[idx];
    }

    if (value < 0 || value > 15) {
      setOutput("VAL OUT RANGE");
      return false;
    }

    int step = patternStep[currentPattern];
    patterns[currentPattern][step] = (uint8_t)value;
    snprintf(msg, 32, "P[%d][%d] = %d", currentPattern, step, (int)value);
    setOutput(msg);
    return true;
  }

  // P.GET - Read current step value (for assignment like A = P.GET)
  if (strcmp(cmd, "GET") == 0) {
    int step = patternStep[currentPattern];
    int32_t value = patterns[currentPattern][step];
    snprintf(msg, 32, "P.GET: %d", (int)value);
    setOutput(msg);
    return true;
  }

  // P.NEXT - Advance to next step
  if (strcmp(cmd, "NEXT") == 0) {
    patternStep[currentPattern]++;
    if (patternStep[currentPattern] >= patternLength[currentPattern]) {
      patternStep[currentPattern] = 0;
    }
    snprintf(msg, 32, "P.NEXT -> %d", patternStep[currentPattern]);
    setOutput(msg);
    return true;
  }

  // P.RESET - Reset step pointer to 0
  if (strcmp(cmd, "RESET") == 0) {
    patternStep[currentPattern] = 0;
    snprintf(msg, 32, "P.RESET");
    setOutput(msg);
    return true;
  }

  // P.ALL <v> - Fill pattern with value
  if (strcmp(cmd, "ALL") == 0) {
    if (tokenCount < 4 || tokens[3].type != TOK_NUMBER) {
      setOutput("P.ALL NEEDS NUM");
      return false;
    }
    int32_t value = tokens[3].numValue;
    if (value < 0 || value > 15) {
      setOutput("VAL OUT RANGE");
      return false;
    }

    for (int i = 0; i < 64; i++) {
      patterns[currentPattern][i] = (uint8_t)value;
    }
    snprintf(msg, 32, "P.ALL %d", (int)value);
    setOutput(msg);
    return true;
  }

  // P.LEN <n> - Set pattern length
  if (strcmp(cmd, "LEN") == 0) {
    if (tokenCount < 4 || tokens[3].type != TOK_NUMBER) {
      setOutput("P.LEN NEEDS NUM");
      return false;
    }
    int32_t len = tokens[3].numValue;
    if (len < 1 || len > 64) {
      setOutput("LEN OUT RANGE");
      return false;
    }
    patternLength[currentPattern] = len;
    snprintf(msg, 32, "P.LEN %d", (int)len);
    setOutput(msg);
    return true;
  }

  setOutput("UNKNOWN P CMD");
  return false;
}

int QuetypeExecutor::findColon(const Token* tokens, int tokenCount) {
  // Find colon delimiter in conditional statements
  for (int i = 0; i < tokenCount; i++) {
    if (tokens[i].type == TOK_COLON) {
      return i;
    }
  }
  return -1;
}

bool QuetypeExecutor::executeCommandString(const char* cmdText) {
  // Re-parse and execute a command string (used for conditional execution)
  QuetypeParser tempParser;
  tempParser.tokenize(cmdText);

  if (!tempParser.parseCommand()) {
    setOutput(tempParser.getErrorMessage());
    return false;
  }

  return execute(tempParser);
}

bool QuetypeExecutor::evaluateCondition(const Token* tokens, int start, int end) {
  // Evaluate boolean condition (e.g., A == 3, B > 5)
  if (start >= end) return false;

  // Find comparison operator
  int opIdx = -1;
  TokenType opType = TOK_EOF;

  for (int i = start; i < end; i++) {
    if (tokens[i].type == TOK_EQEQ || tokens[i].type == TOK_NOTEQ ||
        tokens[i].type == TOK_LT || tokens[i].type == TOK_GT ||
        tokens[i].type == TOK_LTEQ || tokens[i].type == TOK_GTEQ) {
      opIdx = i;
      opType = tokens[i].type;
      break;
    }
  }

  if (opIdx < 0) {
    setOutput("NO COMPARISON");
    return false;
  }

  // Evaluate left side
  int32_t left = evaluateExpression(tokens, start, opIdx);

  // Evaluate right side
  int32_t right = evaluateExpression(tokens, opIdx + 1, end);

  // Perform comparison
  switch (opType) {
    case TOK_EQEQ:  return left == right;
    case TOK_NOTEQ: return left != right;
    case TOK_LT:    return left < right;
    case TOK_GT:    return left > right;
    case TOK_LTEQ:  return left <= right;
    case TOK_GTEQ:  return left >= right;
    default: return false;
  }
}

bool QuetypeExecutor::executeConditional(const QuetypeParser& parser) {
  // Handle IF, PROB, EVERY conditionals
  const Token* tokens = parser.getTokens();
  int tokenCount = parser.getTokenCount();

  if (tokenCount < 3) {
    setOutput("SYNTAX ERROR");
    return false;
  }

  const char* cmd = tokens[0].text;

  // Find colon delimiter
  int colonIdx = findColon(tokens, tokenCount);
  if (colonIdx < 0) {
    setOutput("NO COLON");
    return false;
  }

  bool executeCommand = false;

  // IF condition : command
  if (strcmp(cmd, "IF") == 0) {
    // Evaluate condition between IF and :
    executeCommand = evaluateCondition(tokens, 1, colonIdx);
  }
  // PROB n : command
  else if (strcmp(cmd, "PROB") == 0) {
    if (tokens[1].type != TOK_NUMBER) {
      setOutput("PROB NEEDS NUM");
      return false;
    }
    int32_t prob = tokens[1].numValue;
    if (prob < 0 || prob > 100) {
      setOutput("PROB 0-100");
      return false;
    }
    // Random probability check
    int32_t rand = random(0, 100);
    executeCommand = (rand < prob);
  }
  // EVERY n : command
  else if (strcmp(cmd, "EVERY") == 0) {
    if (tokens[1].type != TOK_NUMBER) {
      setOutput("EVERY NEEDS NUM");
      return false;
    }
    int32_t period = tokens[1].numValue;
    if (period <= 0) {
      setOutput("EVERY > 0");
      return false;
    }
    executeCommand = (tickCounter % period == 0);
  }
  else {
    setOutput("UNKNOWN COND");
    return false;
  }

  // If condition is true, execute the command after :
  if (executeCommand) {
    // Extract command text after colon
    char cmdText[128];
    int cmdLen = 0;

    for (int i = colonIdx + 1; i < tokenCount && tokens[i].type != TOK_EOF; i++) {
      if (cmdLen > 0) {
        cmdText[cmdLen++] = ' ';
      }
      strncpy(cmdText + cmdLen, tokens[i].text, 127 - cmdLen);
      cmdLen += strlen(tokens[i].text);
    }
    cmdText[cmdLen] = '\0';

    // Execute the nested command
    return executeCommandString(cmdText);
  }

  // Condition false - no output
  clearOutput();
  return true;
}

// Advanced functions implementation

void QuetypeExecutor::generateEuclidean(int hits, int steps) {
  // Bjorklund's algorithm for Euclidean rhythms
  if (hits <= 0 || steps <= 0 || hits > steps || steps > 64) {
    return;
  }

  // Clear pattern
  for (int i = 0; i < 64; i++) {
    patterns[currentPattern][i] = 0;
  }

  // Bjorklund's algorithm
  int bucket = 0;
  for (int i = 0; i < steps; i++) {
    bucket += hits;
    if (bucket >= steps) {
      bucket -= steps;
      patterns[currentPattern][i] = 1;
    } else {
      patterns[currentPattern][i] = 0;
    }
  }
}

int32_t QuetypeExecutor::randomRange(int32_t max) {
  // Random number 0 to max-1
  if (max <= 0) return 0;
  return random(0, max);
}

int32_t QuetypeExecutor::lfsr() {
  // 16-bit Linear Feedback Shift Register
  // Taps: 16, 14, 13, 11
  unsigned bit = ((lfsr_state >> 0) ^ (lfsr_state >> 2) ^
                  (lfsr_state >> 3) ^ (lfsr_state >> 5)) & 1;
  lfsr_state = (lfsr_state >> 1) | (bit << 15);
  return (int32_t)(lfsr_state & 0xFFFF);
}

int32_t QuetypeExecutor::drunk(int32_t current, int32_t min, int32_t max) {
  // Random walk within bounds
  if (min >= max) return current;

  int32_t step = random(0, 3) - 1; // -1, 0, or 1
  int32_t result = current + step;

  // Wrap around bounds
  if (result < min) result = min;
  if (result > max) result = max;

  return result;
}

int32_t QuetypeExecutor::wrap(int32_t value, int32_t min, int32_t max) {
  // Wrap value within range
  if (min >= max) return value;

  int32_t range = max - min + 1;
  while (value < min) value += range;
  while (value > max) value -= range;

  return value;
}

int32_t QuetypeExecutor::min(int32_t a, int32_t b) {
  return (a < b) ? a : b;
}

int32_t QuetypeExecutor::max(int32_t a, int32_t b) {
  return (a > b) ? a : b;
}

bool QuetypeExecutor::execute(const QuetypeParser& parser) {
  clearOutput();

  const Token* tokens = parser.getTokens();
  int tokenCount = parser.getTokenCount();

  if (tokenCount == 0) {
    return true; // Empty command
  }

  if (tokens[0].type != TOK_IDENTIFIER) {
    setOutput("SYNTAX ERROR");
    return false;
  }

  const char* cmd = tokens[0].text;

  // Single letter variable - assignment or inc/dec
  if (strlen(cmd) == 1 && cmd[0] >= 'A' && cmd[0] <= 'Z') {
    if (parser.isIncDec()) {
      return executeIncDec(parser);
    }
    if (parser.isAssignment()) {
      return executeAssignment(parser);
    }
    setOutput("SYNTAX ERROR");
    return false;
  }

  // TR commands
  if (parser.isTRCommand()) {
    return executeTR(parser);
  }

  // P commands (Pattern)
  if (parser.isPCommand()) {
    return executePattern(parser);
  }

  // Conditionals (IF, PROB, EVERY)
  if (strcmp(cmd, "IF") == 0 || strcmp(cmd, "PROB") == 0 || strcmp(cmd, "EVERY") == 0) {
    return executeConditional(parser);
  }

  // RESET
  if (strcmp(cmd, "RESET") == 0) {
    return executeReset();
  }

  // BPM <number>
  if (strcmp(cmd, "BPM") == 0) {
    if (tokenCount < 2 || tokens[1].type != TOK_NUMBER) {
      setOutput("BPM NEEDS NUM");
      return false;
    }
    return executeBPM(tokens[1].numValue);
  }

  // PRINT <var>
  if (strcmp(cmd, "PRINT") == 0) {
    if (tokenCount < 2 || tokens[1].type != TOK_IDENTIFIER) {
      setOutput("PRINT NEEDS VAR");
      return false;
    }
    return executePrint(tokens[1].text);
  }

  // EUCLID <hits> <steps>
  if (strcmp(cmd, "EUCLID") == 0) {
    if (tokenCount < 4) {
      setOutput("EUCLID NEEDS 2");
      return false;
    }
    int32_t hits = evaluateExpression(tokens, 1, 2);
    int32_t steps = evaluateExpression(tokens, 2, 3);

    if (hits <= 0 || steps <= 0 || hits > steps || steps > 64) {
      setOutput("BAD EUCLID");
      return false;
    }

    generateEuclidean(hits, steps);
    char msg[32];
    snprintf(msg, 32, "EUCLID %d/%d", (int)hits, (int)steps);
    setOutput(msg);
    return true;
  }

  setOutput("UNKNOWN CMD");
  return false;
}
