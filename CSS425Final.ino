#include <CoopThreads.h>

#include "CoopLCD.h"

CoopThreads<8192> threads(32);
CoopLCD lcd(&threads, 19, 18, 14, 15, 40, 41, 17, 16, 30, 31);


void lcdManager() {
}

void buttonDetect() {
  
}

void setup() {
  lcd.begin();
}

void loop() {
  // repeatedly hand off to threads
  threads.delay(1000);
}
