#ifndef UI_MANAGER_H
#define UI_MANAGER_H

#include <CyanThreads.h>

#include "CoopLCD.h"
#include "Debounce.h"
#include "RotaryEncoder.h"
#include "Wavegen.h"
#include "DigiPot.h"

#define SCREEN_MAIN 0
#define SCREEN_FREQUENCY 1
#define SCREEN_PHASE 2
#define SCREEN_AMPLITUDE 3
#define SCREEN_OFFSET 4

#define MAIN_OPT_COUNT 6
#define MAIN_VISIBLE_OPT_COUNT 3

#define MAIN_POS_OUTPUT 0
#define MAIN_POS_WAVE_TYPE 1
#define MAIN_POS_FREQUENCY 2
#define MAIN_POS_PHASE 3
#define MAIN_POS_AMPLITUDE 4
#define MAIN_POS_OFFSET 5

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

#define SIMPLE_RES_NOTHING 0
#define SIMPLE_RES_CANCEL 1
#define SIMPLE_RES_SAVE 2

const uint32_t AMPLITUDE_SCALE = 237;
const uint32_t AMPLITUDE_SCALE_SQUARE = 42;
const uint32_t AMPLITUDE_ADJUST_SQUARE = 5;
const uint8_t OFFSET_ADJUST = 3;
const uint8_t OFFSET_SCALE = 132;

const float FREQUENCY_MIN = 1.0;
const float FREQUENCY_MAX = 200000.0;

const float PHASE_MAX = 360.0;
const uint8_t PHASE_MAXS[PHASE_DEC_SIZE] = {3, 9, 9};

const uint32_t AMPLITUDE_MAX = 500;
const uint8_t AMPLITUDE_MAXS[AMPL_DEC_SIZE] = {5, 9, 9};

const uint32_t OFFSET_MAX = 500;
const uint8_t OFFSET_MAXS[OFFSET_DEC_SIZE] = {5, 9, 9};

class UIManager {
  ThreadManager *threads;
  CoopLCD *lcd;
  Debounce *forward;
  Debounce *backward;
  RotaryEncoder *rotary;
  Wavegen *wavegen;
  DigiPot *digipot;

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

  // Whether the thing under the cursor is being edited
  bool editCursor = false;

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
  uint8_t frequencyMul = 'k';
  uint8_t frequencyMulEd = 'k';
  // Position of the decimal in the frequency
  // 0 = just after 1st digit
  // 1 = just after 2nd digit
  // ...
  uint8_t frequencyDecPos = 0;
  uint8_t frequencyDecPosEd = 0;
  // warnings when the frequency value is set too high or too low
  bool frequencyWarnMin = false;
  bool frequencyWarnMax = false;

  // Phase offset decimals
  uint8_t phaseDec[PHASE_DEC_SIZE] = {0, 0, 0};
  uint8_t phaseDecEd[PHASE_DEC_SIZE] = {0, 0, 0};
  // phase warnings
  bool phaseWarnMax = false;

  // Amplitude decimals
  uint8_t amplitudeDec[AMPL_DEC_SIZE] = {1, 0, 0};
  uint8_t amplitudeDecEd[AMPL_DEC_SIZE] = {1, 0, 0};
  // amplitude bits to be sent to the potentiometer
  uint8_t amplitudeBits = AMPLITUDE_SCALE / 5;
  // amplitude warnings
  bool amplitudeWarnMax = false;

  // Offset decimals
  uint8_t offsetDec[OFFSET_DEC_SIZE] = {0, 0, 0};
  uint8_t offsetDecEd[OFFSET_DEC_SIZE] = {0, 0, 0};
  // whether the offset is positive or negative
  uint8_t offsetSign = '+';
  uint8_t offsetSignEd = '+';
  // offset bits to be sent to the potentiometer
  uint8_t offsetBits = 0x80 - OFFSET_ADJUST;
  // offset warnings
  bool offsetWarnMax = false;

public:

  UIManager(ThreadManager *threads, CoopLCD *lcd, Debounce *forward, Debounce *backward, RotaryEncoder *rotary, Wavegen *wavegen, DigiPot *digipot)
    : threads(threads), lcd(lcd), forward(forward), backward(backward), rotary(rotary), wavegen(wavegen), digipot(digipot) {}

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

  void phaseRender(uint8_t dec[PHASE_DEC_SIZE]);

  void mainAmplitudeRender(uint8_t y);

  void mainOffsetRender(uint8_t y);

  void voltageRender(uint8_t *dec, uint8_t decSize);

  void frequencyInput(uint8_t input);

  void frequencyCheckBounds(uint8_t dec[FREQ_DEC_SIZE], uint8_t mul, uint8_t decPos);

  void frequencyScreenRender();

  void phaseInput(uint8_t input);

  void phaseCheckBounds(uint8_t dec[PHASE_DEC_SIZE]);

  void phaseScreenRender();

  void amplitudeInput(uint8_t input);

  void setAmplitude();

  void amplitudeCheckBounds(uint8_t dec[AMPL_DEC_SIZE]);

  void amplitudeScreenRender();

  void offsetInput(uint8_t input);

  void offsetCheckBounds(uint8_t dec[OFFSET_DEC_SIZE]);

  void offsetScreenRender();

  uint8_t simpleScreenInput(uint8_t input, uint8_t *dec, const uint8_t *max, uint8_t decSize);

  void editorButtons(uint8_t cursor);
};

#endif
