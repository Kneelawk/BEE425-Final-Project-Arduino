#ifndef LIQUID_CRYSTAL_H
#define LIQUID_CRYSTAL_H

#include <CyanThreads.h>

class CoopLCD {
  ThreadManager *threads;
  uint8_t d0, d1, d2, d3, d4, d5, d6, d7;
  uint8_t regSel, clk;

  bool _cursorOn = false;
  bool _cursorBlink = false;

public:
  CoopLCD(ThreadManager *threads,
                uint8_t d0, uint8_t d1, uint8_t d2, uint8_t d3,
                uint8_t d4, uint8_t d5, uint8_t d6, uint8_t d7,
                uint8_t regSel, uint8_t clk)
                 : threads(threads),
                   d0(d0), d1(d1), d2(d2), d3(d3), d4(d4), d5(d5),
                   d6(d6), d7(d7), regSel(regSel), clk(clk) {}
  
  void begin();

  void clear();

  void setCursorPosition(uint8_t x, uint8_t y);

  void cursorOn(bool on);

  void cursorBlink(bool blink);

  void print(const char *str);

  void writeCommand(uint8_t c);

  void writeChar(uint8_t c);

private:
  void writeData(uint8_t c);
};

#endif
