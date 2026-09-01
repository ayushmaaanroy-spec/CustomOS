#ifndef KERNEL_PAGING_H
#define KERNEL_PAGING_H

#include "types.h"

#define PTE_PRESENT 0x001
#define PTE_WRITE   0x002
#define PTE_USER    0x004

/* Build an identity map covering the low megabyte and every usable RAM region,
 * then set CR0.PG. Requires pmm_init(). */
void paging_init(void);

bool paging_map(uint32_t virt, uint32_t phys, uint32_t flags);
void paging_unmap(uint32_t virt);

/* Physical address backing a virtual one, or 0 if unmapped. */
uint32_t paging_resolve(uint32_t virt);

uint32_t paging_page_tables_used(void);
uint32_t paging_cr3(void);

#endif /* KERNEL_PAGING_H */
