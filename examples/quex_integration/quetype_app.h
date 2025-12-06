#ifndef QUEX_QUETYPE_APP_H
#define QUEX_QUETYPE_APP_H

#include "app_system.h"
#include "pins.h"
#include "quetype_parser.h"
#include "quetype_executor.h"

#define QUETYPE_BUFFER_SIZE 256

class QuetypeApp : public QuexApp {
public:
  QuetypeApp();
  virtual ~QuetypeApp();

  // App identification
  const char* getName() override { return "QUETYPE"; }
  const char* getVersion() override { return "1.0.0"; }
  uint16_t getCapabilities() override {
    return CAP_USB_KEYBOARD;
  }

  // Lifecycle management
  bool initialize() override;
  void cleanup() override;
  void activate() override;
  void deactivate() override;
  void suspend() override;
  void resume() override;

  // Parameter system (minimal - no parameters needed)
  ParameterGroup* getParameterGroups() override;
  int getParameterGroupCount() override;

  // Input handling
  void handleButton(uint8_t button, bool pressed) override;
  void handleEncoder(int delta) override;
  void handleKeyboard(uint8_t keycode, uint8_t modifiers) override;

  // Update loops
  void updateUI() override;
  void updateCore1() override;

  // Display rendering
  void drawLeftPanel() override;
  void drawRightPanel() override;

  // QUETYPE-specific methods
  void addCharacter(char c);
  void deleteCharacter();
  void clearText();
  void processKeycode(uint8_t keycode, uint8_t modifiers);
  void executeCommand();

private:
  // Current input line
  char currentInput[128];
  int inputLength;

  // Command history (last 6 commands)
  char history[6][128];
  int historyCount;

  // System message (displayed above prompt, not in history)
  char systemMessage[128];
  unsigned long messageTime;

  // Keyboard state
  bool keyboardConnected;
  unsigned long lastKeyTime;
  bool shiftPressed;
  bool ctrlPressed;

  // Display state (removed startup message)

  // Minimal parameter group (empty)
  ParameterGroup emptyGroup;

  // Parser and executor
  QuetypeParser parser;
  QuetypeExecutor executor;

  // Helper functions
  char keycodeToChar(uint8_t keycode, bool shift);
  void updateScrollPosition();
};

#endif // QUEX_QUETYPE_APP_H
