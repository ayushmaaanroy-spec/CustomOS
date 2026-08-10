/*
 * kmain.c First C code that runs. Both bootloaders end up here.
 */

#include "types.h"
#include "cpu.h"
#include "console.h"
#include "serial.h"

/* Called from kernel/entry.asm. Declared here so the definition is checked
 * against a prototype, and so the diagnostics below can take its address. */
void kmain(void);

void kmain(void)
{
    /* Bring the UART up early; where it exists it is the primary channel,
     * because unlike a screen its output can be captured and grepped. */
    int uart_status = serial_init();

    console_init(uart_status == 0);

    kputs("  x86-os : 32-bit protected mode kernel\n");

    halt_forever();
}
