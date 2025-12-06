#include "quetype_app.h"
#include <U8g2lib.h>
#include <string.h>

extern U8G2_SH1106_128X64_NONAME_F_2ND_HW_I2C u8g2;

QuetypeApp::QuetypeApp() {
  inputLength = 0;
  historyCount = 0;
  keyboardConnected = false;
  lastKeyTime = 0;
  shiftPressed = false;
  ctrlPressed = false;
  memset(currentInput, 0, 128);
  memset(history, 0, sizeof(history));
  memset(systemMessage, 0, 128);
  messageTime = 0;
}

QuetypeApp::~QuetypeApp() {
}

bool QuetypeApp::initialize() {
  Serial.println("QUETYPE: Initializing...");
  clearText();
  keyboardConnected = false;

  // Add "Quetype 0.1" as first history entry
  strcpy(history[0], "Quetype 0.1");
  historyCount = 1;

  return true;
}

void QuetypeApp::cleanup() {
  Serial.println("QUETYPE: Cleanup");
}

void QuetypeApp::activate() {
  Serial.println("QUETYPE: Activated - Ready for keyboard input");
  setState(APP_ACTIVE);
}

void QuetypeApp::deactivate() {
  Serial.println("QUETYPE: Deactivated");
  setState(APP_INACTIVE);
}

void QuetypeApp::suspend() {
  Serial.println("QUETYPE: Suspended");
  setState(APP_SUSPENDED);
}

void QuetypeApp::resume() {
  Serial.println("QUETYPE: Resumed");
  setState(APP_ACTIVE);
}

ParameterGroup* QuetypeApp::getParameterGroups() {
  return &emptyGroup;
}

int QuetypeApp::getParameterGroupCount() {
  return 0;
}

void QuetypeApp::handleButton(uint8_t button, bool pressed) {
  if (!pressed) return;

  if (button == PIN_ACTION_SIG) {
    // ACTION button - clear all history and input
    clearText();
    Serial.println("QUETYPE: All cleared");
  }
}

void QuetypeApp::handleEncoder(int delta) {
  // Encoder not used in this app
}

void QuetypeApp::handleKeyboard(uint8_t keycode, uint8_t modifiers) {
  Serial.print("QUETYPE: Key=0x");
  Serial.print(keycode, HEX);
  Serial.print(" Mod=0x");
  Serial.println(modifiers, HEX);

  keyboardConnected = true;
  lastKeyTime = millis();

  processKeycode(keycode, modifiers);
}

void QuetypeApp::addCharacter(char c) {
  // Clear system message when user starts typing
  if (inputLength == 0) {
    memset(systemMessage, 0, 128);
    messageTime = 0;
  }

  if (inputLength < 127) {
    currentInput[inputLength] = c;
    inputLength++;
    currentInput[inputLength] = '\0';
  }
}

void QuetypeApp::deleteCharacter() {
  if (inputLength > 0) {
    inputLength--;
    currentInput[inputLength] = '\0';
  }
}

void QuetypeApp::clearText() {
  memset(currentInput, 0, 128);
  memset(history, 0, sizeof(history));
  inputLength = 0;
  historyCount = 0;
}

void QuetypeApp::executeCommand() {
  // Clear any previous system message
  memset(systemMessage, 0, 128);
  messageTime = 0;

  Serial.print("QUETYPE: Executing: ");
  Serial.println(currentInput);

  // Parse and execute command
  parser.tokenize(currentInput);

  if (parser.parseCommand()) {
    // Command parsed successfully, execute it
    if (executor.execute(parser)) {
      // Execution successful, add input command to history
      if (historyCount < 6) {
        strcpy(history[historyCount], currentInput);
        historyCount++;
      } else {
        for (int i = 0; i < 5; i++) {
          strcpy(history[i], history[i + 1]);
        }
        strcpy(history[5], currentInput);
      }

      // Show output as system message (above prompt)
      const char* output = executor.getOutputMessage();
      if (output && strlen(output) > 0) {
        strcpy(systemMessage, output);
        messageTime = millis();
      }
    } else {
      // Execution failed, show error as system message
      const char* errMsg = executor.getOutputMessage();
      if (errMsg && strlen(errMsg) > 0) {
        strcpy(systemMessage, errMsg);
        messageTime = millis();
      }
    }
  } else {
    // Parsing failed, show error as system message
    const char* errMsg = parser.getErrorMessage();
    if (errMsg && strlen(errMsg) > 0) {
      strcpy(systemMessage, errMsg);
      messageTime = millis();
    }
  }

  // Clear current input
  memset(currentInput, 0, 128);
  inputLength = 0;
}

void QuetypeApp::processKeycode(uint8_t keycode, uint8_t modifiers) {
  // Check for modifier keys
  shiftPressed = (modifiers & 0x22) != 0; // Left/Right Shift
  ctrlPressed = (modifiers & 0x11) != 0;  // Left/Right Ctrl

  // Special keys
  if (keycode == 0x2A) { // Backspace
    deleteCharacter();
    return;
  }

  if (keycode == 0x28) { // Enter
    executeCommand();
    return;
  }

  if (keycode == 0x2C) { // Space
    addCharacter(' ');
    return;
  }

  // Convert keycode to character
  char c = keycodeToChar(keycode, shiftPressed);
  if (c != 0) {
    addCharacter(c);
  }
}

char QuetypeApp::keycodeToChar(uint8_t keycode, bool shift) {
  // Letters (0x04-0x1D = a-z) - Always uppercase
  if (keycode >= 0x04 && keycode <= 0x1D) {
    char c = 'A' + (keycode - 0x04); // Always uppercase
    return c;
  }

  // Numbers (0x1E-0x27 = 1-9,0)
  if (keycode >= 0x1E && keycode <= 0x26) {
    if (shift) {
      // Shifted number symbols: !@#$%^&*()
      const char symbols[] = "!@#$%^&*(";
      return symbols[keycode - 0x1E];
    }
    return '1' + (keycode - 0x1E);
  }

  if (keycode == 0x27) { // 0
    return shift ? ')' : '0';
  }

  // Special characters
  switch (keycode) {
    case 0x2D: return shift ? '_' : '-';  // -_
    case 0x2E: return shift ? '+' : '=';  // =+
    case 0x2F: return shift ? '{' : '[';  // [{
    case 0x30: return shift ? '}' : ']';  // ]}
    case 0x31: return shift ? '|' : '\\'; // \|
    case 0x33: return shift ? ':' : ';';  // ;:
    case 0x34: return shift ? '"' : '\''; // '"
    case 0x35: return shift ? '~' : '`';  // `~
    case 0x36: return shift ? '<' : ',';  // ,<
    case 0x37: return shift ? '>' : '.';  // .>
    case 0x38: return shift ? '?' : '/';  // /?
  }

  return 0; // Unknown key
}

void QuetypeApp::updateUI() {
  // UI updates handled in drawLeftPanel/drawRightPanel
}

void QuetypeApp::updateCore1() {
  // No timing-critical operations for QUETYPE
}

void QuetypeApp::drawLeftPanel() {
  // Use full screen (128x64) for interpreter UI
  u8g2.setDrawColor(0);
  u8g2.drawBox(0, 0, 128, 64);
  u8g2.setDrawColor(1);

  u8g2.setFont(u8g2_font_5x7_tf);

  // Draw history (last 6 commands)
  int y = 8;
  for (int i = 0; i < historyCount && i < 6 && y < 48; i++) {
    u8g2.drawStr(2, y, history[i]);
    y += 8;
  }

  // Draw system message one line above prompt (if present)
  if (strlen(systemMessage) > 0) {
    u8g2.setDrawColor(1);
    u8g2.drawStr(2, 52, systemMessage);
  }

  // Draw prompt and current input at bottom (always at y=60)
  int promptY = 60;
  u8g2.drawStr(2, promptY, ">");

  // Draw current input with cursor
  if (inputLength > 0) {
    // Calculate visible portion of input (max ~20 chars)
    int maxChars = 21;
    int startPos = 0;
    if (inputLength > maxChars) {
      startPos = inputLength - maxChars;
    }

    char visibleInput[128];
    strncpy(visibleInput, currentInput + startPos, maxChars);
    visibleInput[maxChars] = '\0';

    u8g2.drawStr(10, promptY, visibleInput);
  }

  // Draw cursor (blinking)
  if ((millis() / 500) % 2 == 0) {
    int cursorX = 10 + u8g2.getStrWidth(currentInput);
    if (inputLength > 21) {
      // If text is scrolled, cursor is at the end of visible area
      char visiblePart[22];
      strncpy(visiblePart, currentInput + (inputLength - 21), 21);
      visiblePart[21] = '\0';
      cursorX = 10 + u8g2.getStrWidth(visiblePart);
    }
    u8g2.drawBox(cursorX, promptY - 6, 2, 6);
  }
}

void QuetypeApp::drawRightPanel() {
  // No right panel - using full screen in drawLeftPanel
}
