# Quetype

TELETYPE-inspired live coding scripting engine for embedded systems.

## Overview

Quetype is a lightweight, embeddable scripting engine inspired by Monome's TELETYPE module. It provides a powerful command-line interface for real-time control of hardware outputs, pattern generation, and algorithmic composition.

**Key Features:**
- **Minimal Memory Footprint**: ~8KB total (parser + executor + pattern buffer)
- **No Dynamic Allocation**: Static buffers for predictable performance
- **Real-time Execution**: Optimized for embedded systems and real-time audio applications
- **TELETYPE Compatibility**: Familiar syntax for existing TELETYPE users

## Implementation Status

**Phase 1-5 Complete** (Fully Functional):
- ✅ Basic commands (RESET, BPM, PRINT)
- ✅ Variables A-Z with arithmetic operations
- ✅ Gate outputs (TR.PULSE/ON/OFF/TOG)
- ✅ Pattern system (8 patterns × 64 steps)
- ✅ Conditional execution (IF/PROB/EVERY)
- ✅ Advanced functions (EUCLID, RND, LFSR, DRUNK, WRAP, MIN, MAX)

**Planned:**
- Phase 6: Script mode with multi-line programs
- Phase 7: Tracker integration

## Architecture

### Parser Layer (`quetype_parser.h/cpp`)
- Tokenizer with 50+ token types
- Operator precedence and expression parsing
- Syntax validation and error reporting

### Executor Layer (`quetype_executor.h/cpp`)
- Command execution engine
- Variable storage (A-Z, 32-bit integers)
- Pattern buffer (8 patterns × 64 steps)
- Function implementations (EUCLID, random generators, utilities)

### Memory Budget
```
Token buffer:    320 bytes (16 tokens × 20 bytes)
Variables:       104 bytes (26 × 4 bytes)
Pattern buffer:  512 bytes (8 × 64 bytes)
Output message:  128 bytes
Total:          ~8KB (including code)
```

## Command Reference

### Variables & Arithmetic
```
A = 10              # Assignment
B = A + 5           # Arithmetic: +, -, *, /, %
C++                 # Increment
D--                 # Decrement
```

### Gate Outputs
```
TR.PULSE 1          # Pulse gate output 1
TR.ON A             # Turn on gate (channel can be variable)
TR.OFF 2            # Turn off gate
TR.TOG 3            # Toggle gate
```

### Patterns
```
P.L 0               # Select pattern 0
P.I 1               # Set current step to 1
P.GET               # Get value at current step
P.NEXT              # Advance to next step
P.RESET             # Reset step counter to 0
P.ALL 1             # Set all steps to 1
P.LEN 16            # Set pattern length to 16
```

### Conditionals
```
IF A > 10 : TR.ON 1         # Conditional execution
PROB 50 : B++               # 50% probability
EVERY 4 : TR.PULSE 2        # Execute every 4th tick
```

### Functions
```
A = RND 100                 # Random 0-99
B = EUCLID 5 16             # Euclidean rhythm (5 hits in 16 steps)
C = LFSR                    # Linear feedback shift register
D = DRUNK A 0 127           # Random walk from A, bounded 0-127
E = WRAP A 0 15             # Wrap value to range
F = MIN A B                 # Minimum of two values
G = MAX A B                 # Maximum of two values
```

## Integration Examples

### Quex Integration (RP2040)
See `examples/quex_integration/` for a complete integration with the Quex modular sequencer platform:
- USB keyboard input with HID support
- OLED display (128x64, SH1106)
- Fullscreen interpreter UI
- Gate output integration
- EEPROM persistence

### Minimal Integration
```cpp
#include "quetype_parser.h"
#include "quetype_executor.h"

QuetypeParser parser;
QuetypeExecutor executor;

void executeCommand(const char* input) {
  parser.tokenize(input);
  if (parser.parseCommand()) {
    if (executor.execute(parser)) {
      // Success - get output message
      Serial.println(executor.getOutputMessage());
    } else {
      // Error
      Serial.println(executor.getOutputMessage());
    }
  } else {
    // Parse error
    Serial.println(parser.getErrorMessage());
  }
}
```

## Hardware Requirements

**Minimum:**
- MCU with 16KB+ RAM
- C++11 compiler
- Arduino framework support (optional)

**Tested Platforms:**
- RP2040 (Raspberry Pi Pico / Waveshare RP2350 Zero)
- Arduino framework with arduino-cli

## Building

### Arduino IDE
1. Copy `src/` files to your sketch directory
2. Include headers in your main sketch
3. Compile and upload

### PlatformIO
```ini
[env:rp2040]
platform = raspberrypi
board = pico
framework = arduino
```

## Documentation

- `docs/Quetype.md` - Complete language specification
- `docs/plan_quetype.md` - Development roadmap and phase details
- `docs/test_commands.md` - Test cases and examples

## Testing

Comprehensive test commands available in `docs/quetype_test_commands.md`:
- Basic command tests
- Variable and arithmetic tests
- Pattern system tests
- Conditional execution tests
- Function tests
- Integration tests

## License

MIT License - See LICENSE file for details

## Credits

Inspired by Monome TELETYPE by Brian Crabtree and the Monome community.

## Contributing

Contributions welcome! Please see CONTRIBUTING.md for guidelines.

## Roadmap

**Current Version**: v1.3.1

**Next Steps:**
- Phase 6: Multi-line script mode
- Phase 7: Tracker integration
- Additional pattern manipulation commands
- MIDI output support
- CV output support (DAC)

## Links

- [Quex Integration](https://github.com/hugelton/Quex) - Full modular sequencer implementation
- [Monome TELETYPE](https://monome.org/docs/teletype/) - Original inspiration
