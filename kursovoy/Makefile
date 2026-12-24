# Makefile — сборка образа диска MiniOS
#
#   make          собрать build/os.img
#   make run      собрать и запустить в QEMU
#   make clean    удалить build/
#
# Нужны: nasm, clang, ld.lld, qemu-system-i386 (Windows, Linux или WSL).
# Вместо LLVM можно взять переносимый Zig (в нём есть clang и ld.lld):
#   make ZIG=E:/kursovoy-tools/zig/zig.exe NASM=E:/kursovoy-tools/nasm/nasm.exe
# На Windows используется PowerShell для подсчёта размера файлов.

NASM    ?= nasm
QEMU    ?= qemu-system-i386
ifdef ZIG
  CC    := $(ZIG) clang
  LD    := $(ZIG) ld.lld
else
  CC    := clang
  LD    := ld.lld
endif

BUILD   := build
CFLAGS  := --target=i386-unknown-none-elf -m16 -march=i386 \
           -ffreestanding -fno-builtin -nostdlib -nostdinc \
           -fno-pic -fno-pie -fno-stack-protector \
           -fno-asynchronous-unwind-tables -fno-unwind-tables \
           -mno-sse -mno-mmx -mno-80387 \
           -Os -Wall -Wextra -Werror -std=c99

C_SRC   := $(wildcard kernel/*.c)
C_OBJ   := $(patsubst kernel/%.c,$(BUILD)/%.o,$(C_SRC))
OBJS    := $(BUILD)/entry.o $(C_OBJ)

IMG_SIZE := 1474560     # образ размером с дискету 1.44 МБ: грузится и как дискета, и как диск

ifeq ($(OS),Windows_NT)
  MKDIR    = if not exist $(BUILD) mkdir $(BUILD)
  RMDIR    = if exist $(BUILD) rmdir /s /q $(BUILD)
  PS       = powershell -NoProfile -ExecutionPolicy Bypass -Command
  SECTORS  = $(shell $(PS) "[math]::Ceiling((Get-Item $(BUILD)/kernel.bin).Length / 512)")
  MAKE_IMG = $(PS) "$$k=[IO.File]::ReadAllBytes('$(BUILD)/kernel.bin'); $$b=[IO.File]::ReadAllBytes('$(BUILD)/boot.bin'); $$img=New-Object byte[] $(IMG_SIZE); [Array]::Copy($$b,$$img,512); [Array]::Copy($$k,0,$$img,512,$$k.Length); [IO.File]::WriteAllBytes('$(BUILD)/os.img',$$img)"
else
  MKDIR    = mkdir -p $(BUILD)
  RMDIR    = rm -rf $(BUILD)
  SECTORS  = $$(( ($$(stat -c %s $(BUILD)/kernel.bin) + 511) / 512 ))
  MAKE_IMG = cat $(BUILD)/boot.bin $(BUILD)/kernel.bin > $(BUILD)/os.img && truncate -s $(IMG_SIZE) $(BUILD)/os.img
endif

.PHONY: all run clean

all: $(BUILD)/os.img

$(BUILD)/entry.o: kernel/entry.asm
	$(MKDIR)
	$(NASM) -f elf32 $< -o $@

$(BUILD)/%.o: kernel/%.c kernel/*.h
	$(MKDIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/kernel.bin: $(OBJS) kernel/linker.ld
	$(LD) -m elf_i386 -T kernel/linker.ld --oformat=binary -Map=$(BUILD)/kernel.map -o $@ $(OBJS)

# Загрузчику при сборке сообщается, сколько секторов занимает ядро
$(BUILD)/boot.bin: boot/boot.asm $(BUILD)/kernel.bin
	$(NASM) -f bin -DKERNEL_SECTORS=$(SECTORS) $< -o $@

$(BUILD)/os.img: $(BUILD)/boot.bin $(BUILD)/kernel.bin
	$(MAKE_IMG)

run: $(BUILD)/os.img
	$(QEMU) -drive format=raw,file=$(BUILD)/os.img,if=floppy -boot a

clean:
	$(RMDIR)
