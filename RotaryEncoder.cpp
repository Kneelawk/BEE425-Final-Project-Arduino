#include "core_pins.h"
#include "RotaryEncoder.h"

void RotaryEncoder::begin() {
  threads->spawn(std::bind(&RotaryEncoder::rotaryLoop, this));
}

void RotaryEncoder::rotaryLoop() {
  bool curRight = defaultValue;
  bool curLeft = defaultValue;
  bool prevRight = defaultValue;
  bool prevLeft = defaultValue;

  uint8_t start = 0;

  while (running) {
    threads->delay(2); // note to self, don't loop with a delay less than 2ms

    curRight = digitalRead(right);
    curLeft = digitalRead(left);

    // FIXME: only reads half a rotary turn which can cause false-positives
    if (start == 2 && curRight == defaultValue) {
      start = 0;
      listener(true);
      // threads->delay(10);
    }

    if (start == 6 && curLeft == defaultValue) {
      start = 0;
      listener(false);
      // threads->delay(10);
    }

    if (start == 1 && curLeft != defaultValue) {
      start = 2;
    }

    if (start == 5 && curRight != defaultValue) {
      start = 6;
    }

    if (curRight != defaultValue && prevRight == defaultValue && curLeft == defaultValue) {
      start = 1;
    }

    if (curLeft != defaultValue && prevLeft == defaultValue && curRight == defaultValue) {
      start = 5;
    }

    prevRight = curRight;
    prevLeft = curLeft;
  }
}
