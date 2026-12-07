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

  while (running) {
    threads->delay(5); // note to self, don't loop with a delay less than 2ms

    curRight = digitalRead(right);
    curLeft = digitalRead(left);

    // FIXME: only reads half a rotary turn which can cause false-positives
    if (curRight != defaultValue && prevRight == defaultValue && curLeft == defaultValue) {
      listener(true);
      // threads->delay(10);
    }

    if (curLeft != defaultValue && prevLeft == defaultValue && curRight == defaultValue) {
      listener(false);
      // threads->delay(10);
    }

    prevRight = curRight;
    prevLeft = curLeft;
  }
}
