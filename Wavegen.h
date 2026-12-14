#ifndef WAVEGEN_H
#define WAVEGEN_H

#include <CyanThreads.h>

#define WAVE_TYPE_SINE 0
#define WAVE_TYPE_SQUARE 1
#define WAVE_TYPE_TRIANGLE 2

class Wavegen {
  ThreadManager *threads;
  uint8_t csPin;

  bool enabled = false;
  uint8_t waveType = 0;

public:

  Wavegen(ThreadManager *threads, uint8_t csPin) : threads(threads), csPin(csPin) {}

  virtual ~Wavegen() {}

  void begin();

  void enable(bool enabled);

  void setWaveType(uint8_t waveType);

  void setFrequency(float frequency);

  void setPhase(float phase);

private:

  void writeBaseCmd();
};

#endif
