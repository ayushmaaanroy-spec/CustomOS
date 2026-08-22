#ifndef KERNEL_KEYBOARD_H
#define KERNEL_KEYBOARD_H

#include "types.h"

/* Drain the controller, hook IRQ1 and unmask it. Requires idt_init() and
 * pic_remap() to have run already. */
void keyboard_init(void);

bool keyboard_available(void);

/* Next decoded character, or 0 if the buffer is empty. Does not block,
 * the buffer is filled from interrupt context, so a spin here would deadlock
 * if interrupts were ever disabled by the caller. */
char keyboard_getc(void);

#endif /* KERNEL_KEYBOARD_H */
