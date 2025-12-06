# Quex Integration Example

This directory contains a complete integration of Quetype with the Quex modular sequencer platform.

## Files

- `quetype_app.h` - QuexApp-compatible application class
- `quetype_app.cpp` - Implementation with UI and keyboard handling

## Features

- **Fullscreen Interpreter UI**: 6-line command history with input prompt
- **USB Keyboard Support**: HID keyboard input with auto-uppercase conversion
- **OLED Display**: 128x64 SH1106 display with custom rendering
- **System Messages**: Error/success messages shown above input line
- **Gate Integration**: Direct access to Quex hardware gate outputs
- **No Parameter Groups**: Fullscreen mode (getParameterGroupCount() == 0)

## Integration Requirements

### Dependencies
```cpp
#include "app_system.h"      // QuexApp base class, Parameter structures
#include <U8g2lib.h>         // OLED display library
#include <Arduino.h>         // Arduino framework
#include "quetype_parser.h"
#include "quetype_executor.h"
```

### External Variables
```cpp
extern bool gateStates[4];   // Gate output states (Quex.ino)
extern U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2;  // Display instance
```

## Key Implementation Details

### Keyboard Input Handling
```cpp
void handleKeyboard(uint8_t keycode, uint8_t modifiers) {
  // Convert HID keycode to ASCII character
  // Auto-convert to uppercase
  // Handle backspace, enter, etc.
}
```

### Display Rendering
```cpp
void drawLeftPanel() {
  // Draw command history (6 lines)
  // Draw system message (above input)
  // Draw prompt and current input
  // Draw cursor
}
```

### Command Execution
```cpp
void executeCommand() {
  // Parse command with QuetypeParser
  // Execute with QuetypeExecutor
  // Handle success/error messages
  // Add to history (only successful commands)
}
```

## Usage in Quex

1. Register the app in `Quex.ino`:
```cpp
#include "quetype_app.h"
QuetypeApp quetypeApp;

void setup() {
  appRegistry.registerApp(&quetypeApp);
  quetypeApp.initialize();
  appRegistry.setCurrentApp(&quetypeApp);
}
```

2. Handle keyboard events:
```cpp
void tuh_hid_report_received_cb(...) {
  if (currentApp && (currentApp->getCapabilities() & CAP_USB_KEYBOARD)) {
    currentApp->handleKeyboard(keycode, modifiers);
  }
}
```

3. Render UI:
```cpp
void loop() {
  if (currentApp->getParameterGroupCount() == 0) {
    // Fullscreen mode
    currentApp->drawLeftPanel();
    currentApp->drawRightPanel();
  }
}
```

## Capabilities

The app declares the following capabilities:
```cpp
uint8_t getCapabilities() const override {
  return CAP_USB_KEYBOARD;
}
```

## Memory Usage

- Executor: ~4KB (variables + pattern buffer)
- Parser: ~2KB (token buffer + code)
- UI: ~2KB (history + input buffers)
- **Total**: ~8KB additional on top of Quex base

## Porting to Other Platforms

To port to a different platform:

1. Replace `QuexApp` inheritance with your app base class
2. Replace `U8G2` calls with your display library
3. Adapt keyboard handling to your input method
4. Update gate output integration:
```cpp
// In quetype_executor.cpp
extern bool gateStates[4];  // Replace with your hardware API
```

## Testing

See `docs/quetype_test_commands.md` for comprehensive test commands.

## Links

- [Quex Repository](https://github.com/hugelton/Quex)
- [Quetype Core](https://github.com/hugelton/Quetype)
