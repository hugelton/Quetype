# Quetype Implementation Plan

Incremental implementation plan for building a TELETYPE-inspired scripting engine on top of the existing Quetype keyboard UI.

---

## Current State (Completed) ✅

- ✅ Fullscreen UI (128x64)
- ✅ Keyboard input handling (USB HID)
- ✅ Prompt ">" and command history (6 lines)
- ✅ Enter key execution trigger
- ✅ History display for output/errors
- ✅ Black background overlay for menus

---

## Phase 1: Command Parser & Error Handling

**Goal**: Parse input strings into tokens and identify commands with proper error messages

### Implementation:

1. **Tokenizer**
   - Split string by whitespace
   - Identify token types: identifier, number, operator, dot
   - Maximum 16 tokens per line (memory efficient)
   - Static buffer allocation (no dynamic memory)

2. **Basic Command Recognition**
   - `BPM <n>` - Set global BPM
   - `RESET` - Clear all variables
   - `PRINT <var>` - Debug output to history

3. **Error Handling**
   - "SYNTAX ERROR" - Unknown command
   - "VALUE ERROR" - Out of range value
   - "UNDEFINED VAR" - Variable not initialized
   - Display errors in history (inverted for distinction)

### Data Structures:

```cpp
enum TokenType {
  TOK_IDENTIFIER,  // TR, BPM, A, etc.
  TOK_NUMBER,      // 123
  TOK_DOT,         // .
  TOK_EQUAL,       // =
  TOK_PLUS,        // +
  TOK_MINUS,       // -
  TOK_MULT,        // *
  TOK_DIV,         // /
  TOK_COLON,       // :
  TOK_EOF
};

struct Token {
  TokenType type;
  char text[16];
  int32_t numValue;
};

Token tokens[16];  // ~320 bytes
int tokenCount;
```

### Functions:

```cpp
void tokenize(const char* input);
bool parseCommand();
void executeCommand();
void showError(const char* msg);
```

---

## Phase 2: Variable System & Gate Outputs

**Goal**: Manage A-Z variables and control physical gate outputs

### Implementation:

1. **Variable Management**
   - `A = 10` - Assignment
   - `A = B + 5` - Arithmetic operations
   - `A++` / `A--` - Increment/Decrement
   - Variables persist until RESET

2. **Gate Output Commands**
   - `TR.PULSE A` - Pulse on channel A (1-4)
   - `TR.PULSE 1` - Pulse on channel 1
   - `TR.ON B` - Set channel B high
   - `TR.OFF C` - Set channel C low
   - `TR.TOG D` - Toggle channel D

3. **Arithmetic Operations**
   - `+`, `-`, `*`, `/`, `%`
   - Operator precedence (simple Pratt parser)
   - Integer-only math (int32_t)

### Data Structures:

```cpp
int32_t variables[26];  // A-Z = 104 bytes
bool gateOutputs[4];    // Current state of gates A,B,C,D

// Map variable names to indices
int getVarIndex(char c) {
  if (c >= 'A' && c <= 'Z') return c - 'A';
  return -1;
}

// Map channel names to indices
int getChannelIndex(char c) {
  switch(c) {
    case 'A': case '1': return 0;
    case 'B': case '2': return 1;
    case 'C': case '3': return 2;
    case 'D': case '4': return 3;
    default: return -1;
  }
}
```

### Quex Integration:

- Write directly to `gateStates[0-3]` (global)
- Core1's `updateGlobalClockCore1()` reads and outputs
- Gate pulse duration: 10ms (configurable)

---

## Phase 3: Pattern System

**Goal**: Pattern buffer management for complex sequencing

### Implementation:

1. **Pattern Buffer**
   - 8 patterns × 64 steps = 512 bytes
   - Each cell: 0-15 value
   - Shared with Quex pattern system

2. **Pattern Commands**
   - `P.L 1` - Select pattern 1 (0-7)
   - `P.I 5` - Write value 5 to current step
   - `A = P.GET` - Read current step value to variable
   - `P.NEXT` - Advance to next step
   - `P.RESET` - Reset step pointer to 0
   - `P.ALL 0` - Fill pattern with value 0
   - `P.LEN 16` - Set pattern length (1-64)

### Data Structures:

```cpp
uint8_t patterns[8][64];  // 512 bytes (shared with Quex)
int currentPattern;       // 0-7
int patternStep[8];       // Step pointer for each pattern
int patternLength[8];     // Length for each pattern (default 64)
```

### Integration:

- Share pattern buffer with Quex apps (BITMAP, POLYS)
- Pattern changes update Quex visual display
- Grid input can edit patterns

---

## Phase 4: Conditionals & Probability

**Goal**: Add expressive live-coding features

### Implementation:

1. **Conditional Execution**
   - `IF A == 3 : TR.PULSE B`
   - `IF A > 5 : A = 0`
   - Comparison operators: `==`, `!=`, `<`, `>`, `<=`, `>=`

2. **Probability Execution**
   - `PROB 30 : TR.PULSE A` - 30% chance to execute
   - `PROB 50 : A++`

3. **Periodic Execution**
   - `EVERY 4 : TR.PULSE A` - Execute every 4 ticks
   - Internal tick counter maintained by app

### Implementation Details:

- `:` delimiter splits condition from command
- Parse left side as boolean expression
- Execute right side only if condition true
- `EVERY` uses modulo of internal tick counter

---

## Phase 5: Advanced Functions

**Goal**: Generative and algorithmic features

### Implementation:

1. **Euclidean Rhythm Generator**
   - `EUCLID 5 16` - Generate 5 hits in 16 steps
   - Writes to currently selected pattern
   - Uses Bjorklund's algorithm

2. **Random Functions**
   - `A = RND 8` - Random value 0-7
   - `A = LFSR` - Linear Feedback Shift Register (pseudo-random)
   - `A = DRUNK A 0 15` - Random walk within bounds

3. **BPM Access**
   - `BPM 140` - Set global BPM
   - `A = BPM` - Read current BPM
   - Direct access to `globalGroups[0].params[0].value`

4. **Utility Functions**
   - `A = WRAP A 0 7` - Wrap value within range
   - `A = MIN B C` - Minimum of two values
   - `A = MAX B C` - Maximum of two values

### Data Structures:

```cpp
uint32_t tickCounter;     // Global tick counter
uint32_t lfsr_state;      // LFSR state
```

---

## Phase 6: Script Mode (Future)

**Goal**: Multi-line scripts with automatic execution

### Implementation:

1. **Script Storage**
   - Store 32 lines in RAM/EEPROM
   - Each line max 64 characters
   - Total: ~2KB

2. **Script Editor**
   - Switch between REPL and EDITOR modes
   - Navigate lines with encoder
   - Edit with keyboard

3. **Auto-Execution**
   - Execute all lines every tick
   - Or execute on specific events (clock, gate input)

4. **Save/Load**
   - Save to EEPROM slots (like patterns)
   - Load on startup

---

## Memory Budget

### Current Usage:
- Flash: 135,100 bytes (3%)
- RAM: 40,876 bytes (7%)

### Additions:

```
Variables A-Z:          104 bytes
Pattern buffer 8x64:    512 bytes
Token buffer:           320 bytes
Execution stack:        100 bytes
Tick counters:           16 bytes
LFSR state:               4 bytes
--------------------------------
Total Phase 1-5:      ~1,056 bytes
```

### After Implementation:
- RAM: ~41,932 bytes (8%) ✅ Acceptable

---

## Implementation Order (Recommended)

### Week 1:
1. **Phase 1** - Command parser (tokenizer + error handling)
   - Files: `quetype_parser.h`, `quetype_parser.cpp`
   - Test with: `RESET`, `PRINT A`, error messages

### Week 2:
2. **Phase 2** - Variables + gate outputs
   - Add: Variable storage, arithmetic, TR commands
   - Test with: `A = 5`, `TR.PULSE A`, `B = A + 3`

3. **Phase 2.5** - BPM access
   - Add: `BPM` read/write
   - Test with: `BPM 140`, `A = BPM`

### Week 3:
4. **Phase 3** - Pattern system
   - Add: Pattern buffer, P commands
   - Test with: `P.L 0`, `P.I 1`, `P.NEXT`

### Week 4:
5. **Phase 4** - Conditionals
   - Add: `IF`, `PROB`, `EVERY`
   - Test with: `IF A > 5 : TR.PULSE 1`

### Week 5:
6. **Phase 5** - Advanced functions
   - Add: `EUCLID`, `RND`, `DRUNK`, etc.
   - Test with: `EUCLID 5 16`, `A = RND 8`

---

## Testing Strategy

### Unit Tests (Per Phase):
- Tokenizer: Test various input strings
- Parser: Test command recognition
- Executor: Test gate outputs, variables
- Error handling: Test invalid inputs

### Integration Tests:
- Quex global parameter access
- Gate output verification (LED/scope)
- Pattern synchronization with other apps
- Real-time performance (execution time < 1ms)

### User Tests:
- Live coding workflow
- Error message clarity
- Response latency
- Memory stability

---

## Code Organization

### New Files:

```
quetype_parser.h       - Tokenizer and parser declarations
quetype_parser.cpp     - Tokenizer and parser implementation
quetype_executor.h     - Command execution engine
quetype_executor.cpp   - Command execution implementation
quetype_functions.h    - Advanced functions (EUCLID, RND, etc.)
quetype_functions.cpp  - Function implementations
```

### Modified Files:

```
quetype_app.h          - Add parser/executor members
quetype_app.cpp        - Integrate parser in executeCommand()
Quex.ino              - Global variable access helpers
```

---

## Design Principles

1. **Deterministic Execution**
   - No dynamic memory allocation
   - Bounded execution time
   - Predictable behavior

2. **Memory Efficiency**
   - Static buffers only
   - Minimal state storage
   - Shared buffers where possible

3. **Error Resilience**
   - Graceful error handling
   - No crashes on invalid input
   - Clear error messages

4. **Quex Integration**
   - Direct access to global parameters
   - Shared pattern buffers
   - Synchronized timing

5. **Live-Coding Friendly**
   - Immediate feedback
   - Visual error display
   - Minimal latency

---

## Future Extensions

### Possible Additions:
- Function definitions (macros)
- Per-pattern clock dividers
- Grid input → trigger events
- Arc integration
- MIDI input/output
- CV output (via DAC)

---

## References

- Quetype.md - Original specification
- TELETYPE documentation
- Bjorklund's algorithm (Euclidean rhythms)
- Pratt parser design

---

## Notes

- Start with Phase 1 to establish solid foundation
- Each phase builds on previous phases
- Test thoroughly before moving to next phase
- Maintain backward compatibility with existing UI
- Keep memory usage under control

---

*Last updated: 2025-11-17*
*Status: Planning phase - ready to begin Phase 1*
