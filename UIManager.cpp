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
    case SCREEN_MAIN:
    default:
      mainInput(input);
      break;
    case SCREEN_FREQUENCY:
      frequencyInput(input);
      break;
    case SCREEN_PHASE:
      phaseInput(input);
      break;
    case SCREEN_AMPLITUDE:
      amplitudeInput(input);
      break;
    case SCREEN_OFFSET:
      offsetInput(input);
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
        case SCREEN_MAIN:
        default:
          mainScreenRender();
          break;
        case SCREEN_FREQUENCY:
          frequencyScreenRender();
          break;
        case SCREEN_PHASE:
          phaseScreenRender();
          break;
        case SCREEN_AMPLITUDE:
          amplitudeScreenRender();
          break;
        case SCREEN_OFFSET:
          offsetScreenRender();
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
      case MAIN_POS_OUTPUT:
        outputActive = !outputActive;
        Serial.print("outputActive: ");
        Serial.println(outputActive);
        // TODO: activate output
        break;

      case MAIN_POS_WAVE_TYPE:
        waveformType++;
        if (waveformType > 2) {
          waveformType = 0;
        }
        Serial.print("waveformType: ");
        Serial.println(waveformType);
        // TODO: set waveform type
        break;
      
      case MAIN_POS_FREQUENCY:
        memcpy(frequencyDecEd, frequencyDec, FREQ_DEC_SIZE);
        frequencyMulEd = frequencyMul;
        frequencyDecPosEd = frequencyDecPos;

        screen = SCREEN_FREQUENCY;
        cursorPos = 0;
        editCursor = false;

        Serial.println("# Screen: Frequency");
        break;

      case MAIN_POS_PHASE:
        memcpy(phaseDecEd, phaseDec, PHASE_DEC_SIZE);

        screen = SCREEN_PHASE;
        cursorPos = 0;
        editCursor = false;

        Serial.println("# Screen: Phase");
        break;

      case MAIN_POS_AMPLITUDE:
        memcpy(amplitudeDecEd, amplitudeDec, AMPL_DEC_SIZE);

        screen = SCREEN_AMPLITUDE;
        cursorPos = 0;
        editCursor = false;

        Serial.println("# Screen: Amplitude");
        break;

      case MAIN_POS_OFFSET:
        memcpy(offsetDecEd, offsetDec, OFFSET_DEC_SIZE);

        screen = SCREEN_OFFSET;
        cursorPos = 0;
        editCursor = false;

        Serial.println("# Screen: Offset");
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
      case MAIN_POS_OUTPUT:
        mainOutputEnableRender(y + 1);
        break;
      case MAIN_POS_WAVE_TYPE:
        mainWaveTypeRender(y + 1);
        break;
      case MAIN_POS_FREQUENCY:
        mainFrequencyRender(y + 1);
        break;
      case MAIN_POS_PHASE:
        mainPhaseRender(y + 1);
        break;
      case MAIN_POS_AMPLITUDE:
        mainAmplitudeRender(y + 1);
        break;
      case MAIN_POS_OFFSET:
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
  
  phaseRender(phaseDec);
}

void UIManager::phaseRender(uint8_t dec[PHASE_DEC_SIZE]) {
  for (uint8_t i = 0; i < PHASE_DEC_SIZE; i++) {
    lcd->writeChar(dec[i] + '0');
  }

  lcd->writeChar('\xDF'); // degree symbol
}

void UIManager::mainAmplitudeRender(uint8_t y) {
  lcd->setCursorPosition(0, y);
  lcd->print(" Amplitude:");

  lcd->setCursorPosition(20 - 5, y);

  voltageRender(amplitudeDec, AMPL_DEC_SIZE);
}

void UIManager::mainOffsetRender(uint8_t y) {
  lcd->setCursorPosition(0, y);
  lcd->print(" Offset:");

  lcd->setCursorPosition(20 - 5, y);

  voltageRender(offsetDec, OFFSET_DEC_SIZE);
}

void UIManager::voltageRender(uint8_t *dec, uint8_t decSize) {
  for (uint8_t i = 0; i < decSize; i++) {
    lcd->writeChar(dec[i] + '0');
    
    if (i == 0) {
      lcd->writeChar('.');
    }
  }

  lcd->writeChar('V');
}

void UIManager::frequencyInput(uint8_t input) {
  if (input == INPUT_RIGHT) {
    if (editCursor) {
      if (cursorPos < FREQ_DEC_SIZE) {
        if (frequencyDecEd[cursorPos] <= 0) {
          frequencyDecEd[cursorPos] = 9;
        } else {
          frequencyDecEd[cursorPos]--;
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
      // why did i do it this way??
      if (cursorPos == frequencyDecPosEd) {
        cursorPos = FREQ_DEC_SIZE;
      } else if (cursorPos == FREQ_DEC_SIZE) {
        // handle decimal point edge case jank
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
    if (editCursor) {
      if (cursorPos < FREQ_DEC_SIZE) {
        if (frequencyDecEd[cursorPos] >= 9) {
          frequencyDecEd[cursorPos] = 0;
        } else {
          frequencyDecEd[cursorPos]++;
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
        // more decimal point edge case jank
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
      editCursor = !editCursor;
    } else if (cursorPos == (FREQ_DEC_SIZE + 2)) {
      // cancel
      screen = SCREEN_MAIN;
      cursorPos = MAIN_POS_FREQUENCY;
      Serial.println("Frequency Cancel");
    } else if (cursorPos == (FREQ_DEC_SIZE + 3)) {
      memcpy(frequencyDec, frequencyDecEd, FREQ_DEC_SIZE);
      frequencyMul = frequencyMulEd;
      frequencyDecPos = frequencyDecPosEd;
      
      screen = SCREEN_MAIN;
      cursorPos = MAIN_POS_FREQUENCY;
      Serial.println("Frequency Set");
      Serial.print("  dec = ");
      for (uint8_t i = 0; i < FREQ_DEC_SIZE; i++) {
        Serial.write(frequencyDec[i] + '0');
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
    screen = SCREEN_MAIN;
    cursorPos = MAIN_POS_FREQUENCY;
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
    if (editCursor) {
      lcd->cursorBlink(true);
    }
  }
}

void UIManager::phaseInput(uint8_t input) {
  uint8_t res = simpleScreenInput(input, phaseDecEd, PHASE_DEC_SIZE);

  if (res) {
    cursorPos = MAIN_POS_PHASE;

    if (res == SIMPLE_RES_SAVE) {
      memcpy(phaseDec, phaseDecEd, PHASE_DEC_SIZE);

      Serial.println("Phase Set");
      Serial.print("  dec = ");
      for (uint8_t i = 0; i < PHASE_DEC_SIZE; i++) {
        Serial.write(phaseDec[i] + '0');
      }
      Serial.println();

      // TODO: set phase
    } else {
      Serial.println("Phase Cancel");
    }
  }
}

const uint8_t PHASE_SCREEN_CENTER_X = (20 - (PHASE_DEC_SIZE + 1)) / 2;
void UIManager::phaseScreenRender() {
  Serial.println("PhaseScreenRender");

  lcd->cursorOn(false);
  lcd->cursorBlink(false);
  lcd->clear();

  lcd->setCursorPosition(0, 0);
  lcd->print("((  Phase Editor  ))");

  lcd->setCursorPosition(PHASE_SCREEN_CENTER_X, EDITOR_SCREEN_CENTER_Y);
  phaseRender(phaseDecEd);

  editorButtons(cursorPos - PHASE_DEC_SIZE);

  if (cursorPos < PHASE_DEC_SIZE) {
    lcd->setCursorPosition(PHASE_SCREEN_CENTER_X + cursorPos, EDITOR_SCREEN_CENTER_Y);
    lcd->cursorOn(true);
    if (editCursor) {
      lcd->cursorBlink(true);
    }
  }
}

void UIManager::amplitudeInput(uint8_t input) {
  uint8_t res = simpleScreenInput(input, amplitudeDecEd, AMPL_DEC_SIZE);
  
  if (res) {
    cursorPos = MAIN_POS_AMPLITUDE;

    if (res == SIMPLE_RES_SAVE) {
      memcpy(amplitudeDec, amplitudeDecEd, AMPL_DEC_SIZE);

      Serial.println("Amplitude Set");
      Serial.print("  dec = ");
      for (uint8_t i = 0; i < AMPL_DEC_SIZE; i++) {
        Serial.write(amplitudeDec[i] + '0');
      }
      Serial.println();

      // TODO: set amplitude
    } else {
      Serial.println("Amplitude Cancel");
    }
  }
}

const uint8_t AMPLITUDE_SCREEN_CENTER_X = (20 - (AMPL_DEC_SIZE + 2)) / 2;
void UIManager::amplitudeScreenRender() {
  Serial.println("AmplitudeScreenRender");

  lcd->cursorOn(false);
  lcd->cursorBlink(false);
  lcd->clear();

  lcd->setCursorPosition(0, 0);
  lcd->print("((Amplitude Editor))");

  lcd->setCursorPosition(AMPLITUDE_SCREEN_CENTER_X, EDITOR_SCREEN_CENTER_Y);
  voltageRender(amplitudeDecEd, AMPL_DEC_SIZE);

  editorButtons(cursorPos - AMPL_DEC_SIZE);

  if (cursorPos < AMPL_DEC_SIZE) {
    lcd->setCursorPosition(AMPLITUDE_SCREEN_CENTER_X + (cursorPos > 0 ? cursorPos + 1 : cursorPos), EDITOR_SCREEN_CENTER_Y);
    lcd->cursorOn(true);
    if (editCursor) {
      lcd->cursorBlink(true);
    }
  }
}

void UIManager::offsetInput(uint8_t input) {
  uint8_t res = simpleScreenInput(input, offsetDecEd, OFFSET_DEC_SIZE);
  
  if (res) {
    cursorPos = MAIN_POS_OFFSET;

    if (res == SIMPLE_RES_SAVE) {
      memcpy(offsetDec, offsetDecEd, OFFSET_DEC_SIZE);

      Serial.println("Offset Set");
      Serial.print("  dec = ");
      for (uint8_t i = 0; i < OFFSET_DEC_SIZE; i++) {
        Serial.write(offsetDec[i] + '0');
      }
      Serial.println();

      // TODO: set offset
    } else {
      Serial.println("Offset Cancel");
    }
  }
}

const uint8_t OFFSET_SCREEN_CENTER_X = (20 - (OFFSET_DEC_SIZE + 2)) / 2;
void UIManager::offsetScreenRender() {
  Serial.println("OffsetScreenRender");

  lcd->cursorOn(false);
  lcd->cursorBlink(false);
  lcd->clear();

  lcd->setCursorPosition(0, 0);
  lcd->print("(( Offset  Editor ))");

  lcd->setCursorPosition(OFFSET_SCREEN_CENTER_X, EDITOR_SCREEN_CENTER_Y);
  voltageRender(offsetDecEd, OFFSET_DEC_SIZE);

  editorButtons(cursorPos - OFFSET_DEC_SIZE);

  if (cursorPos < OFFSET_DEC_SIZE) {
    lcd->setCursorPosition(OFFSET_SCREEN_CENTER_X + (cursorPos > 0 ? cursorPos + 1 : cursorPos), EDITOR_SCREEN_CENTER_Y);
    lcd->cursorOn(true);
    if (editCursor) {
      lcd->cursorBlink(true);
    }
  }
}

uint8_t UIManager::simpleScreenInput(uint8_t input, uint8_t *dec, uint8_t decSize) {
  if (input == INPUT_RIGHT) {
    if (editCursor) {
      if (cursorPos < decSize) {
        if (dec[cursorPos] <= 0) {
          dec[cursorPos] = 9;
        } else {
          dec[cursorPos]--;
        }
      }
    } else if (cursorPos < decSize + 1) {
      cursorPos++;
    } else {
      cursorPos = 0;
    }
  }

  if (input == INPUT_LEFT) {
    if (editCursor) {
      if (cursorPos < decSize) {
        if (dec[cursorPos] >= 9) {
          dec[cursorPos] = 0;
        } else {
          dec[cursorPos]++;
        }
      }
    } else if (cursorPos > 0) {
      cursorPos--;
    } else {
      cursorPos = decSize + 1;
    }
  }

  if (input == INPUT_FORWARD) {
    if (cursorPos < decSize) {
      editCursor = !editCursor;
    } else if (cursorPos == decSize) {
      screen = SCREEN_MAIN;
      redraw = true;
      return SIMPLE_RES_CANCEL;
    } else if (cursorPos == decSize + 1) {
      screen = SCREEN_MAIN;
      redraw = true;
      return SIMPLE_RES_SAVE;
    }
  }

  if (input == INPUT_BACKWARD) {
    screen = SCREEN_MAIN;
    redraw = true;
    return SIMPLE_RES_CANCEL;
  }

  redraw = true;
  return SIMPLE_RES_NOTHING;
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
