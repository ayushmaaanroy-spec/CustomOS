#  x86-os build
#
# The bootloader reads exactly this many sectors. Kept in one place so the
# loader and the build-time size check cannot drift apart.
KERNEL_SECTORS := 64

BUILD := build

  CC        := gcc
  LD        := ld
  OBJCOPY   := objcopy
  OBJDUMP   := objdump
  ARCHFLAGS := -m32
  LDARCH    := -m elf_i386
  TOOLCHAIN := host gcc -m32 (install gcc-multilib if this fails)

ASM   := nasm
QEMU  := qemu-system-i386

# -ffreestanding          no hosted C library, no assumptions about main()
# -fno-builtin            do not rewrite calls into libc functions we lack
# -fno-stack-protector    the guard would call __stack_chk_fail, which is libc
# -fno-pic/-fno-pie       no GOT, no relocations: the image loads at a fixed VA
# -mno-sse/-mmx/-80387    no FPU or vector state is ever initialised, so the
#                         compiler must not use those registers for anything
# -fno-asynchronous-unwind-tables   drops .eh_frame, which is dead weight here
# -MMD -MP emit a .d file per object listing the headers it actually included,
# which is pulled back in below. Without it, editing a header rebuilds nothing
# and the resulting image silently disagrees with the source.
CFLAGS := $(ARCHFLAGS) \
          -MMD -MP \
          -std=gnu11 \
          -ffreestanding -fno-builtin -fno-stack-protector \
          -fno-pic -fno-pie \
          -mno-sse -mno-sse2 -mno-mmx -mno-3dnow -mno-80387 \
          -fno-asynchronous-unwind-tables \
          -Wall -Wextra -Wno-unused-parameter \
          -O2 -g \
          -I kernel

# --no-warn-rwx-segments: this kernel is one flat segment with paging disabled,
# so there is no W^X boundary to enforce and nothing to warn about yet.
LDFLAGS := $(LDARCH) -T linker.ld -nostdlib --build-id=none -z noexecstack \
           $(shell $(LD) --help 2>/dev/null | grep -q 'no-warn-rwx-segments' \
                   && echo --no-warn-rwx-segments)

C_SOURCES   := $(wildcard kernel/*.c)
C_OBJECTS   := $(patsubst kernel/%.c,$(BUILD)/%.o,$(C_SOURCES))

# entry.o must come first: the bootloader jumps to the image's first byte, and
# linker.ld relies on .text.entry being the first input section.
ASM_SOURCES := kernel/entry.asm
ASM_OBJECTS := $(patsubst kernel/%.asm,$(BUILD)/%.o,$(ASM_SOURCES))

OBJECTS := $(ASM_OBJECTS) $(C_OBJECTS)

.PHONY: all clean

all: $(BUILD)/kernel.bin

# Kernel: compiled to ELF objects, linked with the custom script, then stripped
# down to a flat binary. The ELF is kept because it carries the symbols and
# DWARF that gdb needs, the raw image has neither.
$(BUILD)/%.o: kernel/%.asm | $(BUILD)
	$(ASM) -f elf32 -g -F dwarf -o $@ $<

$(BUILD)/%.o: kernel/%.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/kernel.elf: $(OBJECTS) linker.ld
	$(LD) $(LDFLAGS) -o $@ $(OBJECTS)

$(BUILD)/kernel.bin: $(BUILD)/kernel.elf
	$(OBJCOPY) -O binary $< $@
	@size=$$(wc -c < $@); \
	 max=$$(( 512 * $(KERNEL_SECTORS) )); \
	 if [ "$$size" -gt "$$max" ]; then \
	   echo "error: kernel.bin is $$size bytes but the bootloader only reads $$max"; \
	   echo "       raise KERNEL_SECTORS in the Makefile"; \
	   exit 1; \
	 fi; \
	 echo "  kernel      : $$size / $$max bytes"

$(BUILD):
	mkdir -p $(BUILD)

clean:
	rm -rf $(BUILD)

# Header dependencies discovered by the compiler on the previous build. The
# leading dash keeps the first build, when none of these exist yet, quiet.
-include $(C_OBJECTS:.o=.d)
