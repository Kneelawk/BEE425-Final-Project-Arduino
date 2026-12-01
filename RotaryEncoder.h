#ifndef ROTARY_ENCODER_H
#define ROTARY_ENCODER_H

#include <functional>
#include <CyanThreads.h>

#include "Debounce.h"

class RotaryEncoder {
  Debounce *left;
  Debounce *right;
  std::function<void(bool)> listener;

  bool running = true;

  bool leftActive, rightActive;

public:

  RotaryEncoder(Debounce *left, Debounce *right)
    : left(left), right(right), listener(), leftActive(false), rightActive(false) {}

  virtual ~RotaryEncoder() { running = false; }

  void setListener(std::function<void(bool)> listener) { this->listener = listener; }

  void begin();

private:

  void leftListener(bool high);

  void rightListener(bool high);
};

#endif
