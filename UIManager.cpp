#include <cstring>
#include "UIManager.h"

void UIManager::begin() {
  threads->spawn(std::bind(&UIManager::uiMainLoop, this));
  forward->setListener(std::bind(&UIManager::handleForward, this, std::placeholders::_1));
  backward->setListener(std::bind(&UIManager::handleBackward, this, std::placeholders::_1));
  rotary->setListener(std::bind(&UIManager::handleRotary, this, std::placeholders::_1));

  // set the wavegen to produce a 1Hz frequency by default
  wavegen->setFrequency(1000);

  digipot->disable(POT_0);
  digipot->write(POT_1, 0x80 - OFFSET_ADJUST);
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
        
        // activate output
        wavegen->enable(outputActive);
        if (outputActive) {
          digipot->write(POT_0, amplitudeBits);
          digipot->write(POT_1, offsetBits);
        } else {
          digipot->disable(POT_0);
          digipot->write(POT_1, 0x80);
        }
        break;

      case MAIN_POS_WAVE_TYPE:
        waveformType++;
        if (waveformType > 2) {
          waveformType = 0;
        }
        Serial.print("waveformType: ");
        Serial.println(waveformType);

        // set waveform type
        setAmplitude(); // reset amplitude because square waves make a mess
        wavegen->setWaveType(waveformType);
        break;
      
      case MAIN_POS_FREQUENCY:
        memcpy(frequencyDecEd, frequencyDec, FREQ_DEC_SIZE);
        frequencyMulEd = frequencyMul;
        frequencyDecPosEd = frequencyDecPos;
        frequencyWarnMin = false;
        frequencyWarnMax = false;

        screen = SCREEN_FREQUENCY;
        cursorPos = 0;
        editCursor = false;

        Serial.println("# Screen: Frequency");
        break;

      case MAIN_POS_PHASE:
        memcpy(phaseDecEd, phaseDec, PHASE_DEC_SIZE);
        phaseWarnMax = false;

        screen = SCREEN_PHASE;
        cursorPos = 0;
        editCursor = false;

        Serial.println("# Screen: Phase");
        break;

      case MAIN_POS_AMPLITUDE:
        memcpy(amplitudeDecEd, amplitudeDec, AMPL_DEC_SIZE);
        amplitudeWarnMax = false;

        screen = SCREEN_AMPLITUDE;
        cursorPos = 0;
        editCursor = false;

        Serial.println("# Screen: Amplitude");
        break;

      case MAIN_POS_OFFSET:
        memcpy(offsetDecEd, offsetDec, OFFSET_DEC_SIZE);
        offsetSignEd = offsetSign;
        offsetWarnMax = false;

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

  lcd->setCursorPosition(20 - 6, y);

  lcd->writeChar(offsetSign);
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
          case 'M':
            frequencyMulEd = 'k';
            break;
          case 'k':
            frequencyMulEd = ' ';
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
          case ' ':
            frequencyMulEd = 'k';
            break;
          case 'k':
            frequencyMulEd = 'M';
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

      // set frequency
      float frequency = frequencyDec[0];
      for (uint8_t i = 1; i < FREQ_DEC_SIZE; i++) {
        frequency *= 10;
        frequency += frequencyDec[i];
      }

      Serial.print("  freq(no-scale) = ");
      Serial.println(frequency, 3);

      switch (frequencyDecPos) {
        case 0:
        default:
          frequency /= 100.0;
          break;
        case 1:
          frequency /= 10.0;
          break;
        case 2:
          break;
      }

      switch (frequencyMul) {
        case ' ':
        default:
          break;
        case 'k':
          frequency *= 1000.0;
          break;
        case 'M':
          frequency *= 1000000.0;
          break;
      }

      if (frequency > FREQUENCY_MAX) {
        frequency = FREQUENCY_MAX;

        frequencyDec[0] = 2;
        frequencyDec[1] = 0;
        frequencyDec[2] = 0;
        frequencyDecPos = 2;
        frequencyMul = 'k';
      } else if (frequency < FREQUENCY_MIN) {
        frequency = FREQUENCY_MIN;

        frequencyDec[0] = 1;
        frequencyDec[1] = 0;
        frequencyDec[2] = 0;
        frequencyDecPos = 0;
        frequencyMul = ' ';
      }

      Serial.print("  freq = ");
      Serial.println(frequency, 2);

      wavegen->setFrequency(frequency);
    }
  }

  if (input == INPUT_BACKWARD) {
    // cancel
    screen = SCREEN_MAIN;
    cursorPos = MAIN_POS_FREQUENCY;
    Serial.println("Frequency Cancel");
  }

  frequencyCheckBounds(frequencyDecEd, frequencyMulEd, frequencyDecPosEd);

  redraw = true;
}

void UIManager::frequencyCheckBounds(uint8_t dec[FREQ_DEC_SIZE], uint8_t mul, uint8_t decPos) {
  float frequency = dec[0];
  for (uint8_t i = 1; i < FREQ_DEC_SIZE; i++) {
    frequency *= 10;
    frequency += dec[i];
  }

  switch (decPos) {
    case 0:
    default:
      frequency /= 100.0;
      break;
    case 1:
      frequency /= 10.0;
      break;
    case 2:
      break;
  }

  switch (mul) {
    case ' ':
    default:
      break;
    case 'k':
      frequency *= 1000.0;
      break;
    case 'M':
      frequency *= 1000000.0;
      break;
  }

  frequencyWarnMax = frequency > FREQUENCY_MAX;
  frequencyWarnMin = frequency < FREQUENCY_MIN;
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

  if (frequencyWarnMax) {
    lcd->setCursorPosition(FREQUENCY_SCREEN_CENTER_X - 2, 2);
    lcd->print("MAX: 200.kHz");
  } else if (frequencyWarnMin) {
    lcd->setCursorPosition(FREQUENCY_SCREEN_CENTER_X - 2, 2);
    lcd->print("MIN: 1.00Hz");
  }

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
  uint8_t res = simpleScreenInput(input, phaseDecEd, PHASE_MAXS, PHASE_DEC_SIZE);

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

      // set phase
      float phase = phaseDec[0];
      for (uint8_t i = 1; i < PHASE_DEC_SIZE; i++) {
        phase *= 10;
        phase += phaseDec[i];
      }

      Serial.print("  phase = ");
      Serial.println(phase, 1);

      if (phase > PHASE_MAX) {
        phase = PHASE_MAX;

        phaseDec[0] = 3;
        phaseDec[1] = 6;
        phaseDec[2] = 0;
      }

      wavegen->setPhase(phase);
    } else {
      Serial.println("Phase Cancel");
    }
  }

  phaseCheckBounds(phaseDecEd);
}

void UIManager::phaseCheckBounds(uint8_t dec[PHASE_DEC_SIZE]) {
  float phase = dec[0];
  for (uint8_t i = 1; i < PHASE_DEC_SIZE; i++) {
    phase *= 10;
    phase += dec[i];
  }

  phaseWarnMax = phase > PHASE_MAX;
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

  if (phaseWarnMax) {
    lcd->setCursorPosition(PHASE_SCREEN_CENTER_X - 2, 2);
    lcd->print("MAX: 360\xDF");
  }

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
  uint8_t res = simpleScreenInput(input, amplitudeDecEd, AMPLITUDE_MAXS, AMPL_DEC_SIZE);
  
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

      // set amplitude
      setAmplitude();
    } else {
      Serial.println("Amplitude Cancel");
    }
  }

  amplitudeCheckBounds(amplitudeDecEd);
}

void UIManager::setAmplitude() {
  uint32_t fullAmplitude = amplitudeDec[0];
  for (uint8_t i = 1; i < AMPL_DEC_SIZE; i++) {
    fullAmplitude *= 10;
    fullAmplitude += amplitudeDec[i];
  }

  Serial.print("  full ampl = ");
  Serial.println(fullAmplitude);

  if (fullAmplitude > AMPLITUDE_MAX) {
    fullAmplitude = AMPLITUDE_MAX;

    amplitudeDec[0] = 5;
    amplitudeDec[1] = 0;
    amplitudeDec[2] = 0;
  }

  if (waveformType == WAVE_TYPE_SQUARE) {
    // square waves come out at full 3.3V while everything else comes out at 0.6V
    fullAmplitude *= AMPLITUDE_SCALE_SQUARE;
    fullAmplitude -= min(AMPLITUDE_ADJUST_SQUARE, fullAmplitude); // no buffer underflow
  } else {
    fullAmplitude *= AMPLITUDE_SCALE;
  }
  fullAmplitude /= 500;

  if (fullAmplitude > 255) {
    amplitudeBits = 255;
  } else {
    amplitudeBits = (uint8_t) fullAmplitude;
  }

  Serial.print("  amplitude bits = ");
  Serial.println(amplitudeBits);

  if (outputActive) {
    digipot->write(POT_0, amplitudeBits);
  }
}

void UIManager::amplitudeCheckBounds(uint8_t dec[AMPL_DEC_SIZE]) {
  uint32_t fullAmplitude = dec[0];
  for (uint8_t i = 1; i < AMPL_DEC_SIZE; i++) {
    fullAmplitude *= 10;
    fullAmplitude += dec[i];
  }

  amplitudeWarnMax = fullAmplitude > AMPLITUDE_MAX;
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

  if (amplitudeWarnMax) {
    lcd->setCursorPosition(AMPLITUDE_SCREEN_CENTER_X - 2, 2);
    lcd->print("MAX: 5.00V");
  }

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
  if (input == INPUT_RIGHT) {
    if (editCursor) {
      if (cursorPos > 0 && cursorPos < OFFSET_DEC_SIZE + 1) {
        if (offsetDecEd[cursorPos - 1] <= 0) {
          offsetDecEd[cursorPos - 1] = OFFSET_MAXS[cursorPos - 1];
        } else {
          offsetDecEd[cursorPos - 1]--;
        }
      }
    } else if (cursorPos < OFFSET_DEC_SIZE + 2) {
      cursorPos++;
    } else {
      cursorPos = 0;
    }
  }

  if (input == INPUT_LEFT) {
    if (editCursor) {
      if (cursorPos > 0 && cursorPos < OFFSET_DEC_SIZE + 1) {
        if (offsetDecEd[cursorPos - 1] >= OFFSET_MAXS[cursorPos - 1]) {
          offsetDecEd[cursorPos - 1] = 0;
        } else {
          offsetDecEd[cursorPos - 1]++;
        }
      }
    } else if (cursorPos > 0) {
      cursorPos--;
    } else {
      cursorPos = OFFSET_DEC_SIZE + 2;
    }
  }

  if (input == INPUT_FORWARD) {
    if (cursorPos == 0) {
      if (offsetSignEd != '-') {
        offsetSignEd = '-';
      } else {
        offsetSignEd = '+';
      }
    } else if (cursorPos < OFFSET_DEC_SIZE + 1) {
      editCursor = !editCursor;
    } else if (cursorPos == OFFSET_DEC_SIZE + 1) {
      screen = SCREEN_MAIN;
      cursorPos = MAIN_POS_OFFSET;
      Serial.println("Offset Cancel");
    } else if (cursorPos == OFFSET_DEC_SIZE + 2) {
      screen = SCREEN_MAIN;
      cursorPos = MAIN_POS_OFFSET;

      memcpy(offsetDec, offsetDecEd, OFFSET_DEC_SIZE);
      offsetSign = offsetSignEd;

      Serial.println("Offset Set");
      Serial.print("  dec = ");
      for (uint8_t i = 1; i < OFFSET_DEC_SIZE; i++) {
        Serial.write(offsetDec[i] + '0');
      }
      Serial.println();

      // set offset
      uint32_t fullOffset = offsetDec[0];
      for (uint8_t i = 1; i < OFFSET_DEC_SIZE; i++) {
        fullOffset *= 10;
        fullOffset += offsetDec[i];
      }

      Serial.print("  full offset = ");
      Serial.println(fullOffset);

      if (fullOffset > OFFSET_MAX) {
        fullOffset = OFFSET_MAX;
        offsetDec[0] = 5;
        offsetDec[1] = 0;
        offsetDec[2] = 0;
      }

      fullOffset *= OFFSET_SCALE;
      fullOffset /= 500;

      int8_t smallOffset;
      if (fullOffset > 127) {
        smallOffset = 127;
      } else {
        smallOffset = (uint8_t) fullOffset;
      }
      
      if (offsetSign == '-') {
        smallOffset = -smallOffset;
      }

      offsetBits = smallOffset;
      offsetBits ^= 0x80;
      offsetBits -= min(OFFSET_ADJUST, offsetBits);

      if (outputActive) {
        digipot->write(POT_1, offsetBits);
      }
    }
  }

  if (input == INPUT_BACKWARD) {
    screen = SCREEN_MAIN;
    cursorPos = MAIN_POS_OFFSET;
    Serial.println("Offset Cancel");
  }

  offsetCheckBounds(offsetDecEd);

  redraw = true;
}

void UIManager::offsetCheckBounds(uint8_t dec[OFFSET_DEC_SIZE]) {
  uint32_t fullOffset = dec[0];
  for (uint8_t i = 1; i < OFFSET_DEC_SIZE; i++) {
    fullOffset *= 10;
    fullOffset += dec[i];
  }

  offsetWarnMax = fullOffset > OFFSET_MAX;
}

const uint8_t OFFSET_SCREEN_CENTER_X = (20 - (OFFSET_DEC_SIZE + 3)) / 2;
void UIManager::offsetScreenRender() {
  Serial.println("OffsetScreenRender");

  lcd->cursorOn(false);
  lcd->cursorBlink(false);
  lcd->clear();

  lcd->setCursorPosition(0, 0);
  lcd->print("(( Offset  Editor ))");

  lcd->setCursorPosition(OFFSET_SCREEN_CENTER_X, EDITOR_SCREEN_CENTER_Y);
  lcd->writeChar(offsetSignEd);
  voltageRender(offsetDecEd, OFFSET_DEC_SIZE);

  if (offsetWarnMax) {
    lcd->setCursorPosition(OFFSET_SCREEN_CENTER_X - 3, 2);
    lcd->print("MAX: +-5.00V");
  }

  editorButtons(cursorPos - (OFFSET_DEC_SIZE + 1));

  if (cursorPos < OFFSET_DEC_SIZE + 1) {
    lcd->setCursorPosition(OFFSET_SCREEN_CENTER_X + (cursorPos > 1 ? cursorPos + 1 : cursorPos), EDITOR_SCREEN_CENTER_Y);
    lcd->cursorOn(true);
    if (editCursor) {
      lcd->cursorBlink(true);
    }
  }
}

uint8_t UIManager::simpleScreenInput(uint8_t input, uint8_t *dec, const uint8_t *max, uint8_t decSize) {
  if (input == INPUT_RIGHT) {
    if (editCursor) {
      if (cursorPos < decSize) {
        if (dec[cursorPos] <= 0) {
          dec[cursorPos] = max[cursorPos];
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
        if (dec[cursorPos] >= max[cursorPos]) {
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
