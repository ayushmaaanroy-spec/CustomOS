/*
 * paging.c 32-bit two-level paging. Before this every address was physical.
 */

#include "paging.h"
#include "pmm.h"
#include "e820.h"
#include "isr.h"
#include "cpu.h"
#include "string.h"
#include "console.h"

#define ENTRIES_PER_TABLE 1024
#define PAGE_MASK         0xFFFFF000u

static uint32_t *page_directory;
static uint32_t  page_tables_used;

/* Page directory entry bits that only mean anything for a 4 MiB page. */
#define PDE_PS      0x080       /* this entry maps 4 MiB directly, no table  */

static inline void invlpg(uint32_t virt)
{
    __asm__ volatile ("invlpg (%0)" : : "r"(virt) : "memory");
}

static inline void load_cr3(uint32_t phys)
{
    __asm__ volatile ("mov %0, %%cr3" : : "r"(phys) : "memory");
}

static inline uint32_t read_cr3(void)
{
    uint32_t v;
    __asm__ volatile ("mov %%cr3, %0" : "=r"(v));
    return v;
}

/* Both the directory and every table are reached through their *physical*
 * addresses. That only works because this map is an identity map, the moment
 * the kernel moves to a higher half, it needs recursive mapping or a permanent
 * window to reach its own tables at all. */
bool paging_map(uint32_t virt, uint32_t phys, uint32_t flags)
{
    uint32_t dir_index   = virt >> 22;
    uint32_t table_index = (virt >> 12) & 0x3FF;

    if (!(page_directory[dir_index] & PTE_PRESENT)) {
        uint32_t table = pmm_alloc_frame();
        if (table == 0)
            return false;

        memset((void *)(uintptr_t)table, 0, PAGE_SIZE);
        page_directory[dir_index] = table | PTE_PRESENT | PTE_WRITE;
        page_tables_used++;
    }

    uint32_t *table = (uint32_t *)(uintptr_t)(page_directory[dir_index] & PAGE_MASK);
    table[table_index] = (phys & PAGE_MASK) | (flags & 0xFFF) | PTE_PRESENT;

    invlpg(virt);
    return true;
}

void paging_unmap(uint32_t virt)
{
    uint32_t dir_index   = virt >> 22;
    uint32_t table_index = (virt >> 12) & 0x3FF;

    if (!(page_directory[dir_index] & PTE_PRESENT))
        return;

    uint32_t *table = (uint32_t *)(uintptr_t)(page_directory[dir_index] & PAGE_MASK);
    table[table_index] = 0;
    invlpg(virt);
}

uint32_t paging_resolve(uint32_t virt)
{
    uint32_t dir_index   = virt >> 22;
    uint32_t table_index = (virt >> 12) & 0x3FF;

    if (!(page_directory[dir_index] & PTE_PRESENT))
        return 0;

    /* A 4 MiB entry maps memory directly and has no page table under it,
     * following it as though it were a table pointer reads the framebuffer as
     * if it were page tables, which resolves to convincing nonsense. */
    if (page_directory[dir_index] & PDE_PS)
        return (page_directory[dir_index] & 0xFFC00000u) | (virt & 0x3FFFFFu);

    const uint32_t *table =
        (const uint32_t *)(uintptr_t)(page_directory[dir_index] & PAGE_MASK);

    if (!(table[table_index] & PTE_PRESENT))
        return 0;

    return (table[table_index] & PAGE_MASK) | (virt & 0xFFF);
}

void paging_init(void)
{
    page_directory = (uint32_t *)(uintptr_t)pmm_alloc_frame();
    memset(page_directory, 0, PAGE_SIZE);

    /* The low megabyte, unconditionally: the IDT and GDT live down there, so
     * does video memory at 0xB8000, and so does this kernel. Losing any of it
     * across the CR0.PG write means an immediate triple fault. */
    for (uint32_t addr = 0; addr < 0x100000; addr += PAGE_SIZE)
        paging_map(addr, addr, PTE_WRITE);

    /* Then every usable region the firmware reported. Deliberately not the
     * reserved ones: firmware flash windows sit near the top of the 4 GiB
     * space, and mapping out to them would cost megabytes of page tables to
     * describe memory the kernel will never touch. */
    const struct e820_entry *e = e820_entries();
    uint32_t count = e820_count();

    for (uint32_t i = 0; i < count; i++) {
        if (e[i].type != E820_USABLE)
            continue;

        uint64_t start = e[i].base & ~(uint64_t)0xFFF;
        uint64_t end   = e[i].base + e[i].length;

        if (end > 0xFFFFF000ULL)
            end = 0xFFFFF000ULL;

        for (uint64_t addr = start; addr < end; addr += PAGE_SIZE)
            paging_map((uint32_t)addr, (uint32_t)addr, PTE_WRITE);
    }

    load_cr3((uint32_t)(uintptr_t)page_directory);

    /* PG turns the map on. WP is set at the same time so that a read-only page
     * is enforced even in ring 0, without it the kernel silently ignores its
     * own write protection, which makes it useless as a bug detector. */
    uint32_t cr0 = read_cr0();
    cr0 |= (1u << 31) | (1u << 16);
    __asm__ volatile ("mov %0, %%cr0" : : "r"(cr0) : "memory");
}

uint32_t paging_page_tables_used(void) { return page_tables_used; }
uint32_t paging_cr3(void)              { return read_cr3(); }
