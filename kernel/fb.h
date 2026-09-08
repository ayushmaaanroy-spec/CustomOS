#ifndef KERNEL_FB_H
#define KERNEL_FB_H

#include "types.h"

/* Adopt the framebuffer the bootloader described, if there is one.
 * Returns true if a usable framebuffer console is now available. */
bool fb_init(void);

bool fb_available(void);

void fb_putc(char c);
void fb_write(const char *s);
void fb_clear(void);

uint32_t fb_width_chars(void);
uint32_t fb_height_chars(void);

#endif /* KERNEL_FB_H */
