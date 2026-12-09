#include <Arduino.h>

#include "CoopLCD.h"

void CoopLCD::begin() {
  pinMode(d0, OUTPUT);
  pinMode(d1, OUTPUT);
  pinMode(d2, OUTPUT);
  pinMode(d3, OUTPUT);
  pinMode(d4, OUTPUT);
  pinMode(d5, OUTPUT);
  pinMode(d6, OUTPUT);
  pinMode(d7, OUTPUT);

  pinMode(regSel, OUTPUT);
  pinMode(clk, OUTPUT);

  digitalWrite(regSel, LOW);
  digitalWrite(clk, LOW);
  threads->delay(40); // wait for lcd to power up
  writeData(0x30); // wake up
  threads->delay(5); // wait
  writeData(0x30); // Wake up
  threads->delayMicroseconds(160);
  writeData(0x30); // WAKE UP
  threads->delayMicroseconds(160);
  writeData(0x38); // set display mode
  writeData(0x01); // clear display
  threads->delay(3);
  writeData(0x0C); // display on
  writeData(0x06); // entry mode setup
}

void CoopLCD::clear() {
  writeCommand(0x01);
  threads->delay(2);
}

const uint8_t DDRAM_ADDRS[] = {0x0, 0x40, 0x14, 0x54};
void CoopLCD::setCursorPosition(uint8_t x, uint8_t y) {
  uint8_t ddramAddr = (DDRAM_ADDRS[y & 0x3] + x) & 0x7F;
  writeCommand(0x80 | ddramAddr);
}

void CoopLCD::cursorOn(bool on) {
  _cursorOn = on;

  writeData(0x0C | ((!!_cursorOn) << 1) | (!!_cursorBlink));
}

void CoopLCD::cursorBlink(bool blink) {
  _cursorBlink = blink;

  writeData(0x0C | ((!!_cursorOn) << 1) | (!!_cursorBlink));
}

void CoopLCD::print(const char *str) {
  while (*str) {
    writeChar(*str);
    str++;
  }
}

void CoopLCD::writeCommand(uint8_t c) {
  digitalWrite(regSel, LOW);
  writeData(c);
}

void CoopLCD::writeChar(uint8_t c) {
  digitalWrite(regSel, HIGH);
  writeData(c);
}

void CoopLCD::writeData(uint8_t c) {
  // non-register-based data write
  digitalWrite(d0, c & 0x01);
  digitalWrite(d1, c & 0x02);
  digitalWrite(d2, c & 0x04);
  digitalWrite(d3, c & 0x08);
  digitalWrite(d4, c & 0x10);
  digitalWrite(d5, c & 0x20);
  digitalWrite(d6, c & 0x40);
  digitalWrite(d7, c & 0x80);

  // register-based data write could be as simple as
  // GPIO6_DR = (data & mask) | (GPIO6_DR & ~mask);
  // but that requires a specific pin configuration

  // send clock pulse
  digitalWrite(clk, HIGH);
  threads->delayMicroseconds(2);
  digitalWrite(clk, LOW);
  threads->delayMicroseconds(60);
}
