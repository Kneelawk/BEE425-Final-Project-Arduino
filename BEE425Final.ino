#include <CyanThreads.h>

#include "UIManager.h"
#include "CoopLCD.h"

#define LCD_DATA0   19
#define LCD_DATA1   18
#define LCD_DATA2   14
#define LCD_DATA3   15
#define LCD_DATA4   40
#define LCD_DATA5   41
#define LCD_DATA6   17
#define LCD_DATA7   17
#define LCD_REG_SEL 30
#define LCD_CLK     31

#define BUTTON_FORWARD  26
#define BUTTON_BACKWARD 25
#define ROTARY_LEFT     27
#define ROTARY_RIGHT    28

CyanThreads<8192> threads(32);
CoopLCD lcd(&threads, LCD_DATA0, LCD_DATA1, LCD_DATA2, LCD_DATA3, LCD_DATA4, LCD_DATA5, LCD_DATA6, LCD_DATA7, LCD_REG_SEL, LCD_CLK);
Debounce forward(&threads, BUTTON_FORWARD, HIGH);
Debounce backward(&threads, BUTTON_BACKWARD, HIGH);
Debounce left(&threads, ROTARY_LEFT, HIGH);
Debounce right(&threads, ROTARY_RIGHT, HIGH);
RotaryEncoder rotary(&left, &right);
UIManager ui(&threads, &lcd, &forward, &backward);

void setup() {
  Serial.begin(115200);
  lcd.begin();
  ui.begin();
}

void loop() {
  // repeatedly hand off to threads
  threads.delay(1000);
}
