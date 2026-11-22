#include "UIManager.h"

void UIManager::begin() {
  threads->spawn(std::bind(&UIManager::uiMainLoop, this));
}

void UIManager::uiMainLoop() {
  while (running) {
    threads->yield();

    if (needsUpdate) {
      needsUpdate = false;
      switch (screen) {
      case 0:
      default:
        mainScreenRender();
      }
    }
  }
}

void UIManager::mainScreenRender() {
  lcd->setCursorPosition(0, 0);
  lcd->print("## BEE425 WaveGen ##");
  lcd->setCursorPosition(0, 1);
  lcd->print(" Output Enable:");
  lcd->setCursorPosition(19 - 3, 1);
  lcd->print("OFF");
  lcd->setCursorPosition(0, 2);
  lcd->print(" Waveform Type:");
  lcd->setCursorPosition(19 - 4, 2);
  lcd->print("Sine");
  lcd->setCursorPosition(0, 3);
  lcd->print(" Frequency:");
  lcd->setCursorPosition(19 - 7, 3);
  lcd->print("1.00kHz");
}
