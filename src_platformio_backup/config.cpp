#include "config.h"

// Cycle profile concrete definitions (tunable at edit time).
CycleProfile CYCLE_QUICK    { "Quick",    "Rapid freshen-up for light use",  60,  90,  30,  60, 10, 180 }; // ≈45 min
CycleProfile CYCLE_STANDARD { "Standard", "Balanced clean for most gear",   180, 180,  60, 120, 28, 300 }; // ≈3 hr
CycleProfile CYCLE_DEEP     { "Deep",     "Heavy saturation for rank gear", 300, 240, 120, 180, 72, 600 }; // ≈8 hr

bool overrideLid          = DEFAULT_OVERRIDE_LID;
bool overrideFilter       = DEFAULT_OVERRIDE_FILTER;
bool overrideFanFault     = DEFAULT_OVERRIDE_FAN_FAULT;
bool overrideOzoneSafety  = DEFAULT_OVERRIDE_OZONE_SAFETY;
