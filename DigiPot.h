#ifndef DIGIPOT_H
#define DIGIPOT_H

#include <CyanThreads.h>

#define POT_0 1
#define POT_1 2

class DigiPot {
  ThreadManager *threads;
  uint8_t csPin;

public:

  DigiPot(ThreadManager *threads, uint8_t csPin) : threads(threads), csPin(csPin) {}

  virtual ~DigiPot() {}

  void begin();

  void disable(uint8_t pot);

  void write(uint8_t pot, uint8_t data);
};

#endif
