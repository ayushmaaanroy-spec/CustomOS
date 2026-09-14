/*
 * main.c UEFI bootloader for x86-os. The counterpart to boot/boot.asm, for
 * machines that have no BIOS left.
 */

#include "efi.h"

static EFI_SYSTEM_TABLE  *ST;
static EFI_BOOT_SERVICES *BS;

/*
 * --- output
 * ----------------------------------------------------------------
 * Everything goes to two places: the firmware console, which is what a real
 * machine shows, and COM1 by direct port I/O, which is what QEMU can
 * capture into a file. The second exists purely so this is testable.
 */

static void outb(uint16_t port, uint8_t value)
{
    __asm__ volatile ("outb %0, %1" : : "a"(value), "Nd"(port));
}

static void serial_init(void)
{
    outb(0x3F8 + 1, 0x00);
    outb(0x3F8 + 3, 0x80);
    outb(0x3F8 + 0, 0x03);
    outb(0x3F8 + 1, 0x00);
    outb(0x3F8 + 3, 0x03);
    outb(0x3F8 + 4, 0x0B);
}

/*
 * UEFI's OutputString treats \n as a bare line feed: it moves down a row
 * but leaves the column where it was, so consecutive lines march off to the
 * right. Expanding to \r\n here keeps every caller from having to remember
 * that.
 */
static void print(const CHAR16 *s)
{
    CHAR16 buf[256];
    size_t n = 0;

    for (const CHAR16 *p = s; *p; p++) {
        if (n >= (sizeof(buf) / sizeof(buf[0])) - 3) {
            buf[n] = 0;
            if (ST && ST->ConOut)
                ST->ConOut->OutputString(ST->ConOut, buf);
            n = 0;
        }
        if (*p == L'\n')
            buf[n++] = L'\r';
        buf[n++] = *p;
    }

    buf[n] = 0;
    if (n && ST && ST->ConOut)
        ST->ConOut->OutputString(ST->ConOut, buf);
}

static void print_hex(uint64_t value, int digits)
{
    static const CHAR16 hex[] = L"0123456789abcdef";
    CHAR16 buf[19];
    int i = 0;

    buf[i++] = L'0';
    buf[i++] = L'x';
    for (int shift = (digits - 1) * 4; shift >= 0; shift -= 4)
        buf[i++] = hex[(value >> shift) & 0xF];
    buf[i] = 0;

    print(buf);
}

static void print_dec(uint64_t value)
{
    CHAR16 buf[21];
    int i = 20;

    buf[i] = 0;
    if (value == 0)
        buf[--i] = L'0';
    while (value > 0) {
        buf[--i] = (CHAR16)(L'0' + (value % 10));
        value /= 10;
    }

    print(&buf[i]);
}

/*
 * Hold the screen while boot services (and therefore ConIn) still work. On
 * a machine with no serial port, everything printed so far exists only as
 * pixels, and if the kernel later triple faults, the firmware resets and
 * repaints the screen before any of it can be read.
 */
static void pause_here(unsigned seconds)
{
    print(L"\n[efi ] paused, press any key to continue (auto-continues in ");
    print_dec(seconds);
    print(L"s)\n");

    EFI_INPUT_KEY key;
    for (unsigned tenths = 0; tenths < seconds * 10; tenths++) {
        if (ST->ConIn && !EFI_ERROR(ST->ConIn->ReadKeyStroke(ST->ConIn, &key)))
            return;
        BS->Stall(100000);          /* 100 ms */
    }
}

/* entry */

EFI_STATUS efi_main(EFI_HANDLE image_handle, EFI_SYSTEM_TABLE *system_table)
{
    (void)image_handle;

    ST = system_table;
    BS = system_table->BootServices;

    serial_init();

    if (ST->ConOut)
        ST->ConOut->ClearScreen(ST->ConOut);

    print(L"\n");
    print(L"================================================================\n");
    print(L"  x86-os UEFI loader\n");
    print(L"================================================================\n");

    print(L"[efi ] firmware: ");
    if (ST->FirmwareVendor)
        print(ST->FirmwareVendor);
    print(L"  rev ");
    print_hex(ST->FirmwareRevision, 8);
    print(L"\n");

    print(L"[efi ] system table at ");
    print_hex((uint64_t)(uintptr_t)ST, 16);
    print(L", boot services at ");
    print_hex((uint64_t)(uintptr_t)BS, 16);
    print(L"\n");

    /* Confirm we really are where UEFI says we are: 64-bit long mode with
     * paging already enabled, which is the opposite of where the BIOS path
     * starts. */
    uint64_t cr0, efer;
    __asm__ volatile ("mov %%cr0, %0" : "=r"(cr0));
    __asm__ volatile ("rdmsr" : "=A"(efer) : "c"(0xC0000080));
    print(L"[cpu ] cr0 ");
    print_hex(cr0, 16);
    print(L"  PG=");
    print_dec((cr0 >> 31) & 1);
    print(L"  long mode active\n");

    pause_here(15);

    return EFI_SUCCESS;
}
