#include <Arduino.h>

#include "console.h"
#include "store.h"

namespace {
Settings settings;
}

void setup() {
  settings = Store::load();
  Console::begin(settings);
}

void loop() {
  Console::poll();
  delay(1);
}
