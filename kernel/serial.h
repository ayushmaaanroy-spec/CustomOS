#ifndef KERNEL_SERIAL_H
#define KERNEL_SERIAL_H

#include "types.h"

#define COM1_BASE 0x3F8
#define COM2_BASE 0x2F8

/* Configure COM1 for 38400 baud, 8 data bits, no parity, 1 stop bit.
 * Returns 0 on success, -1 if the presence probe found no UART. */
int  serial_init(void);

void serial_putc(char c);
void serial_write(const char *s);

/* COM1's line status register as the firmware left it, sampled before the
 * kernel wrote to the port. Bit 0 set means a byte was already waiting. */
uint8_t serial_inherited_lsr(void);

/* True if a UART was actually found at COM1. Most modern laptops have none. */
bool serial_present(void);

#endif /* KERNEL_SERIAL_H */
