#ifndef KERNEL_CONSOLE_H
#define KERNEL_CONSOLE_H

#include "types.h"
#include <stdarg.h>

/* Character sink. */
typedef void (*putc_fn)(char);

/* Enable output only when the UART is available. */
void console_init(bool use_serial);

void kputc(char c);
void kputs(const char *s);

/* Handles %c %s %d %i %u %x %X %p and %%, plus the '-' and '0' flags and a
 * width, so things like %08x work. No floating point, the FPU is never
 * turned on. */
void kprintf(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
void kvprintf(putc_fn out, const char *fmt, va_list ap);

#endif /* KERNEL_CONSOLE_H */
