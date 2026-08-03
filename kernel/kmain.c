/*
 * kmain.c First C code that runs. Both bootloaders end up here.
 */

#include "types.h"
#include "cpu.h"

/* Called from kernel/entry.asm. Declared here so the definition is checked
 * against a prototype, and so the diagnostics below can take its address. */
void kmain(void);

void kmain(void)
{
    halt_forever();
}
