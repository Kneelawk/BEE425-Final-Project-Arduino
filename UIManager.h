#ifndef UI_MANAGER_H
#define UI_MANAGER_H

#include <CyanThreads.h>

#include "CoopLCD.h"
#include "Debounce.h"
#include "RotaryEncoder.h"

#define MAIN_OPT_COUNT 6
#define MAIN_VISIBLE_OPT_COUNT 3

#define EDITOR_SCREEN_CENTER_Y 1

#define FREQ_DEC_SIZE 3
#define PHASE_DEC_SIZE 3
#define AMPL_DEC_SIZE 3
#define OFFSET_DEC_SIZE 3

#define INPUT_FORWARD 1
#define INPUT_BACKWARD 2
#define INPUT_LEFT 4
#define INPUT_RIGHT 8
#define INPUT_ROTARY_MASK 0xC

class UIManager {
  ThreadManager *threads;
  CoopLCD *lcd;
  Debounce *forward;
  Debounce *backward;
  RotaryEncoder *rotary;

  bool running = true;

  // whether the display needs update
  bool redraw = true;

  // whether the display is currently updating
  bool redrawLock = false;

  // what screen the display is on
  // 0: main screen
  // 1: frequency select
  // 2: phase select
  // 3: amplitude select
  // 4: offset select
  uint8_t screen = 0;

  // Cursor position on the current screen
  // Main screen:
  //   0: Output Enable
  //   1: Waveform Select
  //   2: Frequency Select
  //   3: Phase Select
  //   4: Amplitude Select
  //   5: Offset Select
  // Frequency Screen:
  //   0: high end decimal
  //   1: middle decimal
  //   2: low end decimal
  //   3: decimal point
  //   4: metric scale
  //   5: Cancel
  //   6: Set
  // Phase/Amplitude/Offset Screens:
  //   0: High end decimal
  //   1: middle decimal
  //   2: low end decimal
  //   3: Cancel
  //   4: Set
  uint8_t cursorPos = 0;

  // How far the main screen has scrolled
  uint8_t mainScreenScroll = 0;

  // Whether the output is on right now
  bool outputActive = false;

  // waveform type
  // 0: sine wave
  // 1: triangle wave
  // 2: square wave
  uint8_t waveformType = 0;

  // Decimals in the display frequency
  uint8_t frequencyDec[FREQ_DEC_SIZE] = {1, 0, 0};
  uint8_t frequencyDecEd[FREQ_DEC_SIZE] = {1, 0, 0};
  // Metric frequency multiplier
  // ' ' = * 10^0
  // 'k' = * 10^3
  // 'M' = * 10^6
  uint8_t frequencyMul = ' ';
  uint8_t frequencyMulEd = ' ';
  // Position of the decimal in the frequency
  // 0 = just after 1st digit
  // 1 = just after 2nd digit
  // ...
  uint8_t frequencyDecPos = 0;
  uint8_t frequencyDecPosEd = 0;
  // Whether the thing under the cursor is being edited
  bool frequencyEditCursor = false;

  // Phase offset decimals
  uint8_t phaseDec[PHASE_DEC_SIZE] = {0, 0, 0};

  // Amplitude decimals
  uint8_t amplitudeDec[AMPL_DEC_SIZE] = {1, 0, 0};

  // Offset decimals
  uint8_t offsetDec[OFFSET_DEC_SIZE] = {0, 0, 0};

public:

  UIManager(ThreadManager *threads, CoopLCD *lcd, Debounce *forward, Debounce *backward, RotaryEncoder *rotary) : threads(threads), lcd(lcd), forward(forward), backward(backward), rotary(rotary) {}

  virtual ~UIManager() { running = false; }

  // Starts up the UI manager main loop thread
  void begin();

private:

  void inputLock();

  void handleForward(bool press);

  void handleBackward(bool press);

  void handleRotary(bool right);

  void handleInput(uint8_t input);

  void uiMainLoop();

  void mainInput(uint8_t input);

  void mainScreenRender();

  void mainOutputEnableRender(uint8_t y);

  void mainWaveTypeRender(uint8_t y);

  void mainFrequencyRender(uint8_t y);

  void frequencyRender(uint8_t dec[FREQ_DEC_SIZE], uint8_t mul, uint8_t decPos);

  void mainPhaseRender(uint8_t y);

  void mainAmplitudeRender(uint8_t y);

  void mainOffsetRender(uint8_t y);

  void frequencyInput(uint8_t input);

  void frequencyScreenRender();

  void editorButtons(uint8_t cursor);
};

#endif
