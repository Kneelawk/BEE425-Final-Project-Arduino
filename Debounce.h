#ifndef DEBOUNCE_H
#define DEBOUNCE_H

#include <functional>
#include <CyanThreads.h>

#define DEBOUNCE_TIME 50

class Debounce {
  ThreadManager *threads;
  uint8_t pin;
  bool defaultValue;
  std::function<void(bool)> listener;

  bool running = true;

public:

  Debounce(ThreadManager *threads, uint8_t pin, bool defaultValue)
    : threads(threads), pin(pin), defaultValue(defaultValue), listener() {}

  virtual ~Debounce() { running = false; }

  void setListener(std::function<void(bool)> listener) { this->listener = listener; }

  void begin();

private:

  void debounceLoop();
};

#endif
