#ifndef QUEX_QUETYPE_EXECUTOR_H
#define QUEX_QUETYPE_EXECUTOR_H

#include <stdint.h>
#include "quetype_parser.h"

class QuetypeExecutor {
public:
  QuetypeExecutor();

  bool execute(const QuetypeParser& parser);
  void reset();
  const char* getOutputMessage();

  int32_t getVariable(char name);
  void setVariable(char name, int32_t value);

private:
  int32_t variables[26];
  char outputMessage[128];

  // Pattern system (8 patterns × 64 steps)
  uint8_t patterns[8][64];
  int currentPattern;
  int patternStep[8];
  int patternLength[8];

  // Tick counter for EVERY command
  uint32_t tickCounter;

  // LFSR state for pseudo-random generation
  uint32_t lfsr_state;

  int getVarIndex(char c);
  void setOutput(const char* msg);
  void clearOutput();

  bool executeReset();
  bool executeBPM(int32_t bpm);
  bool executePrint(const char* varName);
  bool executeAssignment(const QuetypeParser& parser);
  bool executeIncDec(const QuetypeParser& parser);
  bool executeTR(const QuetypeParser& parser);
  bool executePattern(const QuetypeParser& parser);
  bool executeConditional(const QuetypeParser& parser);

  int32_t evaluateExpression(const Token* tokens, int start, int end);
  bool evaluateCondition(const Token* tokens, int start, int end);
  int findColon(const Token* tokens, int tokenCount);
  bool executeCommandString(const char* cmdText);

  // Advanced functions
  void generateEuclidean(int hits, int steps);
  int32_t randomRange(int32_t max);
  int32_t lfsr();
  int32_t drunk(int32_t current, int32_t min, int32_t max);
  int32_t wrap(int32_t value, int32_t min, int32_t max);
  int32_t min(int32_t a, int32_t b);
  int32_t max(int32_t a, int32_t b);
};

#endif
