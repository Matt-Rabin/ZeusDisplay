// Serial console for runtime override toggles and diagnostics.
//   Commands:
//     help
//     override                       print states
//     override <lid|filter|fan|ozone> <on|off>
//     state                          print current cycle phase + timing
//     abort                          trigger user abort
//     sensors                        print raw sensor values
#pragma once

namespace zeus::console {
  void begin();
  void poll();       // call every loop
}
