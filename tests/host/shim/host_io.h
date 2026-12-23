#ifndef HOST_IO_H
#define HOST_IO_H

#include <stdint.h>

namespace host {
extern unsigned long g_millis;
extern uint8_t g_pins[32];
extern int g_analog[8];
}  // namespace host

#endif  // HOST_IO_H
