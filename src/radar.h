// The two radar serial ports, and setting up the LD2412.
#pragma once
#include "radar_frames.h"
#include "settings_logic.h"

namespace Radar {
void begin(const Settings &s);
void poll();                        // never blocks
bool latest(RadarReading &out);     // true once for each new reading
const Position *positions();        // three targets from the LD2450, logged only
bool silent();                      // no reading for 10 s
bool outPin();
bool found2412();                   // has sent at least one reading
bool found2450();
bool configure(const Settings &s);  // starts in the background; false when the port is not open
bool setupFailed();                 // the LD2412 refused or ignored its settings
}  // namespace Radar
