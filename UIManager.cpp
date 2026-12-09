#include <cstring>
#include "UIManager.h"

void UIManager::begin() {
  threads->spawn(std::bind(&UIManager::uiMainLoop, this));
  forward->setListener(std::bind(&UIManager::handleForward, this, std::placeholders::_1));
  backward->setListener(std::bind(&UIManager::handleBackward, this, std::placeholders::_1));
  rotary->setListener(std::bind(&UIManager::handleRotary, this, std::placeholders::_1));
}

void UIManager::inputLock() {
  while (redrawLock) {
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
    case 1:
      frequencyInput(input);
      break;
  }
}

void UIManager::uiMainLoop() {
  while (running) {
    threads->yield();

    // Serial.print("c");

    if (redraw) {
      Serial.println("redrawing...");
      redrawLock = true;
      redraw = false;
      switch (screen) {
        case 0:
        default:
          mainScreenRender();
          break;
        case 1:
          frequencyScreenRender();
          break;
      }
      redrawLock = false;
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
      
      case 2:
        memcpy(frequencyDecEd, frequencyDec, FREQ_DEC_SIZE);
        frequencyMulEd = frequencyMul;
        frequencyDecPosEd = frequencyDecPos;
        frequencyEditCursor = false;

        screen = 1;
        cursorPos = 0;

        Serial.println("# Screen: Frequency");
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
  redraw = true;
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
  // lcd->cursorOn(true);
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

  frequencyRender(frequencyDec, frequencyMul, frequencyDecPos);
}

void UIManager::frequencyRender(uint8_t dec[FREQ_DEC_SIZE], uint8_t mul, uint8_t decPos) {
  for (uint8_t i = 0; i < FREQ_DEC_SIZE; i++) {
    lcd->writeChar(dec[i] + '0');
    
    if (i == decPos) {
      lcd->writeChar('.');
    }
  }

  if (mul != ' ') {
    lcd->writeChar(mul);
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

void UIManager::frequencyInput(uint8_t input) {
  if (input == INPUT_RIGHT) {
    if (frequencyEditCursor) {
      if (cursorPos < FREQ_DEC_SIZE) {
        if (frequencyDecEd[cursorPos] >= 9) {
          frequencyDecEd[cursorPos] = 0;
        } else {
          frequencyDecEd[cursorPos]++;
        }
      } else if (cursorPos == FREQ_DEC_SIZE) {
        if (frequencyDecPosEd < (FREQ_DEC_SIZE - 1)) {
          frequencyDecPosEd++;
        }
      } else if (cursorPos == FREQ_DEC_SIZE + 1) {
        switch (frequencyMulEd) {
          case ' ':
            frequencyMulEd = 'k';
            break;
          case 'k':
            frequencyMulEd = 'M';
            break;
        }
      }
    } else if (cursorPos < (FREQ_DEC_SIZE + 3)) {
      // weird decimal point jank
      if (cursorPos == frequencyDecPosEd) {
        cursorPos = FREQ_DEC_SIZE;
      } else if (cursorPos == FREQ_DEC_SIZE) {
        // handle decimal point edge case
        if (frequencyDecPosEd + 1 == FREQ_DEC_SIZE) {
          cursorPos = FREQ_DEC_SIZE + 1;
        } else {
          cursorPos = frequencyDecPosEd + 1;
        }
      } else if (cursorPos == (FREQ_DEC_SIZE - 1)) {
        cursorPos = FREQ_DEC_SIZE + 1;
      } else {
        cursorPos++;
      }
    } else {
      cursorPos = 0;
    }
  }

  if (input == INPUT_LEFT) {
    if (frequencyEditCursor) {
      if (cursorPos < FREQ_DEC_SIZE) {
        if (frequencyDecEd[cursorPos] <= 0) {
          frequencyDecEd[cursorPos] = 9;
        } else {
          frequencyDecEd[cursorPos]--;
        }
      } else if (cursorPos == FREQ_DEC_SIZE) {
        if (frequencyDecPosEd > 0) {
          frequencyDecPosEd--;
        }
      } else if (cursorPos == FREQ_DEC_SIZE + 1) {
        switch (frequencyMulEd) {
          case 'M':
            frequencyMulEd = 'k';
            break;
          case 'k':
            frequencyMulEd = ' ';
            break;
        }
      }
    } else if (cursorPos > 0) {
      // weird decimal point jank
      if (cursorPos == frequencyDecPosEd + 1) {
        // handle decimal point edge case jank
        if (frequencyDecPosEd + 1 == FREQ_DEC_SIZE) {
          cursorPos = frequencyDecPosEd;
        } else {
          cursorPos = FREQ_DEC_SIZE;
        }
      } else if (cursorPos == FREQ_DEC_SIZE) {
        cursorPos = frequencyDecPosEd;
      } else if (cursorPos == FREQ_DEC_SIZE + 1) {
        if (frequencyDecPosEd + 1 == FREQ_DEC_SIZE) {
          cursorPos = FREQ_DEC_SIZE;
        } else {
          cursorPos = FREQ_DEC_SIZE - 1;
        }
      } else {
        cursorPos--;
      }
    } else {
      cursorPos = (FREQ_DEC_SIZE + 3);
    }
  }

  if (input == INPUT_FORWARD) {
    if (cursorPos < (FREQ_DEC_SIZE + 2)) {
      frequencyEditCursor = !frequencyEditCursor;
    } else if (cursorPos == (FREQ_DEC_SIZE + 2)) {
      // cancel
      screen = 0;
      cursorPos = 2;
      Serial.println("Frequency Cancel");
    } else if (cursorPos == (FREQ_DEC_SIZE + 3)) {
      memcpy(frequencyDec, frequencyDecEd, FREQ_DEC_SIZE);
      frequencyMul = frequencyMulEd;
      frequencyDecPos = frequencyDecPosEd;
      
      screen = 0;
      cursorPos = 2;
      Serial.println("Frequency Set");
      Serial.print("  dec = ");
      for (uint8_t i = 0; i < FREQ_DEC_SIZE; i++) {
        Serial.print(frequencyDec[i] + '0');
      }
      Serial.println();
      Serial.print("  decPos = ");
      Serial.println(frequencyDecPos);
      Serial.print("  mul = ");
      Serial.println(frequencyMul);

      // TODO: set frequency
    }
  }

  if (input == INPUT_BACKWARD) {
    // cancel
    screen = 0;
    cursorPos = 2;
    Serial.println("Frequency Cancel");
  }

  redraw = true;
}

const uint8_t FREQUENCY_SCREEN_CENTER_X = (20 - (FREQ_DEC_SIZE + 4)) / 2;
void UIManager::frequencyScreenRender() {
  Serial.println("FrequencyScreenRender");

  lcd->cursorOn(false);
  lcd->cursorBlink(false);
  lcd->clear();

  lcd->setCursorPosition(0, 0);
  lcd->print("((Frequency Editor))");

  lcd->setCursorPosition(FREQUENCY_SCREEN_CENTER_X, EDITOR_SCREEN_CENTER_Y);
  frequencyRender(frequencyDecEd, frequencyMulEd, frequencyDecPosEd);

  editorButtons(cursorPos - (FREQ_DEC_SIZE + 2));

  if (cursorPos < (FREQ_DEC_SIZE + 2)) {
    lcd->setCursorPosition(FREQUENCY_SCREEN_CENTER_X + (cursorPos == FREQ_DEC_SIZE ? frequencyDecPosEd + 1 : ((cursorPos > frequencyDecPosEd && cursorPos <= FREQ_DEC_SIZE) ? cursorPos + 1 : cursorPos)), EDITOR_SCREEN_CENTER_Y);
    lcd->cursorOn(true);
    if (frequencyEditCursor) {
      lcd->cursorBlink(true);
    }
  }
}

void UIManager::editorButtons(uint8_t cursor) {
  lcd->setCursorPosition(0, 3);

  lcd->print("     [Cancel");
  if (cursor == 0) {
    lcd->writeChar('\xFF');
  } else {
    lcd->writeChar(']');
  }

  lcd->print(" [Save");
  if (cursor == 1) {
    lcd->writeChar('\xFF');
  } else {
    lcd->writeChar(']');
  }

  if (cursor == 0) {
    lcd->setCursorPosition(5, 3);
    lcd->cursorBlink(true);
  } else if (cursor == 1) {
    lcd->setCursorPosition(14, 3);
    lcd->cursorBlink(true);
  }
}
