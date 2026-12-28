// USB serial: one command per line in, one line of JSON out. Lines that start with # are log messages.
#pragma once

namespace Console {
void begin();
void poll();  // never blocks
}  // namespace Console
