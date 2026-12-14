#include <cmath>
#include "core_pins.h"
#include <SPI.h>

#include "Wavegen.h"

#define CMD_RESET_BITS      0b0000'0001'1100'0000U
#define CMD_SQUARE_BITS     0b0000'0000'0110'1000U
#define CMD_TRIANGLE_BITS   0b0000'0000'0000'0010U
#define CMD_FREQ_SET_BITS   0b0010'0000'0000'0000U

#define FREQ_REG_BITS       0b0100'0000'0000'0000U
#define PHASE_REG_BITS      0b1100'0000'0000'0000U

const SPISettings settings(8000000, MSBFIRST, SPI_MODE2);

const float FREQ_SCALE = (pow(2.0, 28.0))/25.0e6;
const float PHASE_SCALE = 4096.0/360.0;

void Wavegen::begin() {
  pinMode(csPin, OUTPUT);
  digitalWrite(csPin, HIGH);

  SPI.beginTransaction(settings);

  digitalWrite(csPin, LOW);
  SPI.transfer16(CMD_RESET_BITS);
  digitalWrite(csPin, HIGH);

  threads->delayNanoseconds(10);

  SPI.endTransaction();
}

void Wavegen::enable(bool enabled) {
  this->enabled = enabled;

  writeBaseCmd();
}

void Wavegen::setWaveType(uint8_t waveType) {
  this->waveType = waveType;

  writeBaseCmd();
}

void Wavegen::setFrequency(float frequency) {
  Serial.print("FREQ_SCALE: ");
  Serial.println(FREQ_SCALE, 5);

  float mul = frequency * FREQ_SCALE;
  uint32_t mulInt = (uint32_t) (mul + 0.5);

  uint16_t lsb = mulInt & 0x3FFF;
  uint16_t msb = (mulInt >> 14) & 0x3FFF;

  writeBaseCmd(); // initialize things

  SPI.beginTransaction(settings);

  digitalWrite(csPin, LOW);
  SPI.transfer16(FREQ_REG_BITS | lsb);
  SPI.transfer16(FREQ_REG_BITS | msb);
  digitalWrite(csPin, HIGH);

  threads->delayNanoseconds(10);

  SPI.endTransaction();
}

void Wavegen::setPhase(float phase) {
  Serial.print("PHASE_SCALE: ");
  Serial.println(PHASE_SCALE, 5);

  float mul = phase * PHASE_SCALE;
  uint16_t mulInt = ((uint16_t) (mul + 0.5)) & 0xFFF;

  SPI.beginTransaction(settings);

  digitalWrite(csPin, LOW);
  SPI.transfer16(PHASE_REG_BITS | mulInt);
  digitalWrite(csPin, HIGH);

  threads->delayNanoseconds(10);

  SPI.endTransaction();
}

void Wavegen::writeBaseCmd() {
  uint16_t data = CMD_FREQ_SET_BITS;
  if (!enabled) {
    data |= CMD_RESET_BITS;
  }
  switch (waveType) {
    case WAVE_TYPE_SINE:
    default:
      break;
    case WAVE_TYPE_SQUARE:
      data |= CMD_SQUARE_BITS;
      break;
    case WAVE_TYPE_TRIANGLE:
      data |= CMD_TRIANGLE_BITS;
      break;
  }

  SPI.beginTransaction(settings);

  digitalWrite(csPin, LOW);
  SPI.transfer16(data);
  digitalWrite(csPin, HIGH);

  threads->delayNanoseconds(10);

  SPI.endTransaction();
}
