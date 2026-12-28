#include <Arduino.h>

#include "console.h"

void setup() {
  Console::begin();
}

void loop() {
  Console::poll();
  delay(1);
}
