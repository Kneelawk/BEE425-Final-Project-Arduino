#include <SPI.h>

#include <CyanThreads.h>

#include "UIManager.h"
#include "CoopLCD.h"

#define LCD_DATA0   40
#define LCD_DATA1   41
#define LCD_DATA2   14
#define LCD_DATA3   15
#define LCD_DATA4   16
#define LCD_DATA5   17
#define LCD_DATA6   18
#define LCD_DATA7   19
#define LCD_REG_SEL 38
#define LCD_CLK     37

#define BUTTON_FORWARD  34
#define BUTTON_BACKWARD 33
#define ROTARY_LEFT     35
#define ROTARY_RIGHT    36

#define WAVEGEN_CS 10
#define DIGIPOT_CS 9

CyanThreads<8192> threads(32);
CoopLCD lcd(&threads, LCD_DATA0, LCD_DATA1, LCD_DATA2, LCD_DATA3, LCD_DATA4, LCD_DATA5, LCD_DATA6, LCD_DATA7, LCD_REG_SEL, LCD_CLK);
Debounce forward(&threads, BUTTON_FORWARD, HIGH);
Debounce backward(&threads, BUTTON_BACKWARD, HIGH);
RotaryEncoder rotary(&threads, ROTARY_LEFT, ROTARY_RIGHT, HIGH);
Wavegen wavegen(&threads, WAVEGEN_CS);
DigiPot digipot(&threads, DIGIPOT_CS);
UIManager ui(&threads, &lcd, &forward, &backward, &rotary, &wavegen, &digipot);

void setup() {
  Serial.begin(115200);

  pinMode(BUTTON_FORWARD, INPUT_PULLUP);
  pinMode(BUTTON_BACKWARD, INPUT_PULLUP);
  pinMode(ROTARY_LEFT, INPUT_PULLUP);
  pinMode(ROTARY_RIGHT, INPUT_PULLUP);
  Serial.println("Startup from the solitary planet, again");

  SPI.begin();
  Serial.println("But there's a language that I never spoke");

  wavegen.begin();
  Serial.println("And it's clogging up inside my throat");

  digipot.begin();
  Serial.println("Electric connections");

  lcd.begin();
  Serial.println("that were dormant now ignite");
  yield();

  forward.begin();
  backward.begin();
  rotary.begin();
  Serial.println("It's like another part of sight");

  ui.begin();
  Serial.println("A second eyelid that was closed before");
}

void loop() {
  // repeatedly hand off to threads
  threads.delay(100);
  // threads.yield();
}
