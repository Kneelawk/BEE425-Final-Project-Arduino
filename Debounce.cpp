#include "core_pins.h"
#include "Debounce.h"

void Debounce::begin() {
  threads->spawn(std::bind(&Debounce::debounceLoop, this));
}

void Debounce::debounceLoop() {
  bool lastValue = defaultValue;
  bool currentValue = defaultValue;

  while (running) {
    threads->delay(DEBOUNCE_TIME);

    currentValue = digitalRead(pin);
    if (currentValue != lastValue) {
      lastValue = currentValue;

      threads->delay(DEBOUNCE_TIME);

      if (digitalRead(pin) == currentValue) {
        listener(currentValue);
      }
    }
  }
}
