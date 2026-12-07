#ifndef ROTARY_ENCODER_H
#define ROTARY_ENCODER_H

#include <functional>
#include <CyanThreads.h>

#include "Debounce.h"

class RotaryEncoder {
  ThreadManager *threads;
  uint8_t left;
  uint8_t right;
  std::function<void(bool)> listener;

  bool running = true;

  bool defaultValue;

public:

  RotaryEncoder(ThreadManager *threads, uint8_t left, uint8_t right, bool defaultValue)
    : threads(threads), left(left), right(right), listener(), defaultValue(defaultValue) {}

  virtual ~RotaryEncoder() { running = false; }

  void setListener(std::function<void(bool)> listener) { this->listener = listener; }

  void begin();

private:

  void rotaryLoop();
};

#endif
