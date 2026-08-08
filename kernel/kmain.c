/*
 * kmain.c First C code that runs. Both bootloaders end up here.
 */

#include "types.h"
#include "cpu.h"
#include "serial.h"

/* Called from kernel/entry.asm. Declared here so the definition is checked
 * against a prototype, and so the diagnostics below can take its address. */
void kmain(void);

void kmain(void)
{
    if (serial_init() == 0)
        serial_write("x86-os entered protected mode\n");
    halt_forever();
}
