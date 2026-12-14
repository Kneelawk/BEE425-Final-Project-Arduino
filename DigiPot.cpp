#include "core_pins.h"
#include <SPI.h>

#include "DigiPot.h"

#define CMD_WRITE 0b0001'0000'0000'0000U
#define CMD_SHTDN 0b0010'0000'0000'0000U

const SPISettings settings(4000000, MSBFIRST, SPI_MODE0);

void DigiPot::begin() {
  pinMode(csPin, OUTPUT);
  digitalWrite(csPin, HIGH);
}

void DigiPot::disable(uint8_t pot) {
  Serial.println("DigiPot Disable:");
  Serial.print("  pot = ");
  Serial.println(pot);
  uint16_t cmd = CMD_SHTDN | ((pot & 0x3) << 8);
  Serial.print("  cmd = ");
  Serial.println(cmd);

  SPI.beginTransaction(settings);

  digitalWrite(csPin, LOW);
  SPI.transfer16(cmd);
  digitalWrite(csPin, HIGH);

  SPI.endTransaction();
}

void DigiPot::write(uint8_t pot, uint8_t data) {
  Serial.println("DigiPot Write:");
  Serial.print("  pot = ");
  Serial.println(pot);
  Serial.print("  data = ");
  Serial.println(data);
  uint16_t cmd = CMD_WRITE | ((pot & 0x3) << 8) | data;
  Serial.print("  cmd = ");
  Serial.println(cmd);

  SPI.beginTransaction(settings);

  digitalWrite(csPin, LOW);
  SPI.transfer16(cmd);
  digitalWrite(csPin, HIGH);

  SPI.endTransaction();
}
