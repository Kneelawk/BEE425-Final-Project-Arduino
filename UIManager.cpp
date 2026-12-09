#include "UIManager.h"

void UIManager::begin() {
  threads->spawn(std::bind(&UIManager::uiMainLoop, this));
  forward->setListener(std::bind(&UIManager::handleForward, this, std::placeholders::_1));
  backward->setListener(std::bind(&UIManager::handleBackward, this, std::placeholders::_1));
  rotary->setListener(std::bind(&UIManager::handleRotary, this, std::placeholders::_1));
}

void UIManager::inputLock() {
  while (updating) {
    threads->delay(5);
  }
}

void UIManager::handleForward(bool press) {
  if (press) {
    Serial.println("forward");
    handleInput(INPUT_FORWARD);
  }
}

void UIManager::handleBackward(bool press) {
  if (press) {
    Serial.println("backward");
    handleInput(INPUT_BACKWARD);
  }
}

void UIManager::handleRotary(bool right) {
  if (right) {
    Serial.println("right");
    handleInput(INPUT_RIGHT);
  } else {
    Serial.println("left");
    handleInput(INPUT_LEFT);
  }
}

void UIManager::handleInput(uint8_t input) {
  inputLock();

  switch (screen) {
    case 0:
    default:
      mainInput(input);
      break;
  }
}

void UIManager::uiMainLoop() {
  while (running) {
    threads->yield();

    // Serial.print("c");

    if (needsUpdate) {
      Serial.println("needsUpdate");
      updating = true;
      needsUpdate = false;
      switch (screen) {
        case 0:
        default:
          mainScreenRender();
          break;
      }
      updating = false;
    }
  }
}

void UIManager::mainInput(uint8_t input) {
  if ((input & INPUT_ROTARY_MASK) != 0) {
    if (input == INPUT_RIGHT && cursorPos < 5) {
      cursorPos++;
    }

    if (input == INPUT_LEFT && cursorPos > 0) {
      cursorPos--;
    }

    if (cursorPos < mainScreenScroll) {
      mainScreenScroll = cursorPos;
    }

    if (cursorPos > mainScreenScroll + 2) {
      mainScreenScroll = cursorPos - 2;
    }

    Serial.print("cursorPos: ");
    Serial.println(cursorPos);
    Serial.print("mainScreenScroll: ");
    Serial.println(mainScreenScroll);
  } else if (input == INPUT_FORWARD) {
    switch (cursorPos) {
      case 0:
        outputActive = !outputActive;
        Serial.print("outputActive: ");
        Serial.println(outputActive);
        // TODO: activate output
        break;

      case 1:
        waveformType++;
        if (waveformType > 2) {
          waveformType = 0;
        }
        Serial.print("waveformType: ");
        Serial.println(waveformType);
        // TODO: set waveform type
        break;

      default:
        Serial.print("Bad cursor pos: ");
        Serial.println(cursorPos);
        cursorPos = 0;
        mainScreenScroll = 0;
        break;
    }
  }

  Serial.println("Setting needsUpdate");
  needsUpdate = true;
}

void UIManager::mainScreenRender() {
  Serial.println("MainScreenRender");

  lcd->cursorOn(false);
  lcd->cursorBlink(false);
  lcd->clear();
  
  lcd->setCursorPosition(0, 0);
  lcd->print("[[ BEE425 WaveGen ]]");

  for (uint8_t i = 0; i < MAIN_OPT_COUNT; i++) {
    if (i < mainScreenScroll) {
      continue;
    }

    uint8_t y = i - mainScreenScroll;

    if (y >= MAIN_VISIBLE_OPT_COUNT) {
      continue;
    }

    switch (i) {
      case 0:
        mainOutputEnableRender(y + 1);
        break;
      case 1:
        mainWaveTypeRender(y + 1);
        break;
      case 2:
        mainFrequencyRender(y + 1);
        break;
      case 3:
        mainPhaseRender(y + 1);
        break;
      case 4:
        mainAmplitudeRender(y + 1);
        break;
      case 5:
        mainOffsetRender(y + 1);
        break;
    }
  }

  if (cursorPos < mainScreenScroll) {
    cursorPos = mainScreenScroll;
  }

  if (cursorPos >= mainScreenScroll + 3) {
    cursorPos = mainScreenScroll + 2;
  }

  lcd->setCursorPosition(0, cursorPos - mainScreenScroll + 1);
  lcd->cursorOn(true);
  lcd->cursorBlink(true);
}

void UIManager::mainOutputEnableRender(uint8_t y) {
  lcd->setCursorPosition(0, y);
  lcd->print(" Output Enable:");

  if (outputActive) {
    lcd->setCursorPosition(20 - 2, y);
    lcd->print("ON");
  } else {
    lcd->setCursorPosition(20 - 3, y);
    lcd->print("OFF");
  }
}

void UIManager::mainWaveTypeRender(uint8_t y) {
  lcd->setCursorPosition(0, y);
  lcd->print(" Wave Type:");

  switch (waveformType) {
    case 0:
    lcd->setCursorPosition(20 - 4, y);
    lcd->print("Sine");
    break;
    case 1:
    lcd->setCursorPosition(20 - 6, y);
    lcd->print("Square");
    break;
    case 2:
    lcd->setCursorPosition(20 - 8, y);
    lcd->print("Triangle");
    break;
    default:
    Serial.print("Encountered invalid waveform type: ");
    Serial.println(waveformType);
    lcd->setCursorPosition(20 - 3, y);
    lcd->print("ERR");
    break;
  }
}

void UIManager::mainFrequencyRender(uint8_t y) {
  lcd->setCursorPosition(0, y);
  lcd->print(" Frequency:");

  uint8_t size = 7;
  if (frequencyMul == ' ') {
    size = 6;
  }

  lcd->setCursorPosition(20 - size, y);

  for (uint8_t i = 0; i < FREQ_DEC_SIZE; i++) {
    lcd->writeChar(frequencyDec[i] + '0');
    
    if (i == frequencyDecPos) {
      lcd->writeChar('.');
    }
  }

  if (frequencyMul != ' ') {
    lcd->writeChar(frequencyMul);
  }

  lcd->print("Hz");
}

void UIManager::mainPhaseRender(uint8_t y) {
  lcd->setCursorPosition(0, y);
  lcd->print(" Phase:");

  lcd->setCursorPosition(20 - 4, y);
  
  for (uint8_t i = 0; i < PHASE_DEC_SIZE; i++) {
    lcd->writeChar(phaseDec[i] + '0');
  }

  lcd->writeChar('\xDF'); // degree symbol
}

void UIManager::mainAmplitudeRender(uint8_t y) {
  lcd->setCursorPosition(0, y);
  lcd->print(" Amplitude:");

  lcd->setCursorPosition(20 - 5, y);

  for (uint8_t i = 0; i < AMPL_DEC_SIZE; i++) {
    lcd->writeChar(amplitudeDec[i] + '0');
    
    if (i == 0) {
      lcd->writeChar('.');
    }
  }

  lcd->writeChar('V');
}

void UIManager::mainOffsetRender(uint8_t y) {
  lcd->setCursorPosition(0, y);
  lcd->print(" Offset:");

  lcd->setCursorPosition(20 - 5, y);

  for (uint8_t i = 0; i < OFFSET_DEC_SIZE; i++) {
    lcd->writeChar(offsetDec[i] + '0');
    
    if (i == 0) {
      lcd->writeChar('.');
    }
  }

  lcd->writeChar('V');
}
