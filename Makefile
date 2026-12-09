export PATH := $(HOME)/opt/cross/bin:/usr/bin:/bin:$(PATH)

.PHONY: all clean fclean re

SRC_DIR := src
OBJ_DIR := obj

C_SRCS   := $(shell find $(SRC_DIR) -name "*.c")
ASM_SRCS := $(shell find $(SRC_DIR) -name "*.asm")
OBJS := $(patsubst $(SRC_DIR)/%.c, $(OBJ_DIR)/%.o, $(filter %.c, $(C_SRCS))) \
        $(patsubst $(SRC_DIR)/%.asm, $(OBJ_DIR)/%.o, $(filter %.asm, $(ASM_SRCS)))

AS := nasm
ASFLAGSKERNEL := -felf64 -g -F dwarf
CC := x86_64-elf-gcc
CFLAGSKERNEL := -std=gnu99 -ffreestanding -Og -Wall -Wextra -Wpedantic -m64 -mcmodel=kernel -mgeneral-regs-only -mno-red-zone -gdwarf-4 -fno-omit-frame-pointer \
          -Isrc/kernel/include \
          -Isrc/arch/x64/include \
		  -DARCH_X86_64
LINKER := x86_64-elf-gcc
LDFLAG := -ffreestanding -T linker.ld -O2 -nostdlib -lgcc -z max-page-size=0x1000 \
          -Isrc/include \
          -Isrc/kernel/include \
          -Isrc/arch/x64/include

RM := rm -f
DIR_DUP = mkdir -p $(@D)

all: build/SnakeOS.iso

build/SnakeOS.iso: SnakeOS.elf
	$(DIR_DUP)
	mv SnakeOS.elf build/iso/boot
	grub-mkrescue -o build/SnakeOS.iso build/iso

SnakeOS.elf: $(OBJS)
	$(LINKER) $(LDFLAG) -o $@ $^

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	$(DIR_DUP)
	$(CC) $(CFLAGSKERNEL) -c -o $@ $<

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.asm
	$(DIR_DUP)
	$(AS) $(ASFLAGSKERNEL) -o $@ $<

clean: 
	$(RM) -r obj

fclean:
	$(MAKE) clean
	$(RM) build/SnakeOS.iso

re:
	$(MAKE) fclean
	$(MAKE) all
