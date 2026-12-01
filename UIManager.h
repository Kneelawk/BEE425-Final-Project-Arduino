#ifndef UI_MANAGER_H
#define UI_MANAGER_H

#include <CyanThreads.h>

#include "CoopLCD.h"
#include "Debounce.h"
#include "RotaryEncoder.h"

class UIManager {
  ThreadManager *threads;
  CoopLCD *lcd;
  Debounce *forward;
  Debounce *backward;

  bool running = true;

  // whether the display needs update
  bool needsUpdate = true;

  // what screen the display is on
  // 0: main screen
  // 1: waveform select
  // 2: frequency select
  // 3: phase select
  // 4: amplitude select
  // 5: offset select
  uint32_t screen = 0;

  // Cursor position on the current screen
  // Main screen:
  //   0: Output Enable
  //   1: Waveform Select
  //   2: Frequency Select
  //   3: Phase Select
  //   4: Amplitude Select
  //   5: Offset Select
  // Waveform Screen:
  //   0: Waveform type
  //   1: Cancel
  //   2: Set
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
  uint32_t cursorPos = 0;

  // How far the main screen has scrolled
  uint32_t mainScreenScroll = 0;

  // Whether the output is on right now
  bool outputActive = false;

  // waveform type
  // 0: sine wave
  // 1: triangle wave
  // 2: square wave
  uint32_t waveformType = 0;

  // Decimals in the display frequency
  uint8_t frequencyDec[3] = {1, 0, 0};
  // Metric frequency multiplier
  // ' ' = * 10^0
  // 'k' = * 10^3
  uint8_t frequencyMul = ' ';
  // Position of the decimal in the frequency
  // 0 = just after 1st digit
  // 1 = just after 2nd digit
  // ...
  uint32_t frequencyDecPos = 0;

  // Phase offset decimals
  uint8_t phaseDec[3] = {0, 0, 0};

  // Amplitude decimals
  uint8_t amplitudeDec[3] = {1, 0, 0};

  // Offset decimals
  uint8_t offsetDec[3] = {0, 0, 0};

public:

  UIManager(ThreadManager *threads, CoopLCD *lcd, Debounce *forward, Debounce *backward) : threads(threads), lcd(lcd), forward(forward), backward(backward) {}

  virtual ~UIManager() { running = false; }

  // Starts up the UI manager main loop thread
  void begin();

private:

  void uiMainLoop();

  void mainScreenRender();
};

#endif
