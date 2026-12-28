#include <Arduino.h>

#include "console.h"
#include "unit.h"

void setup() {
  Console::begin();
  Unit::begin();
}

void loop() {
  Console::poll();
  Unit::poll();
  delay(1);
}
