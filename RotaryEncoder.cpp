#include "RotaryEncoder.h"

void RotaryEncoder::begin() {
  left->setListener(std::bind(&RotaryEncoder::leftListener, this, std::placeholders::_1));
  right->setListener(std::bind(&RotaryEncoder::rightListener, this, std::placeholders::_1));
}

void RotaryEncoder::leftListener(bool high) {
  if (!high && rightActive && !leftActive) {
    listener(false);
  }
  leftActive = !high;
}

void RotaryEncoder::rightListener(bool high) {
  if (!high && leftActive && !rightActive) {
    listener(true);
  }
  rightActive = !high;
}
