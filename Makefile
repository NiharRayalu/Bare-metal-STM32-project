# Needs the Arm GNU toolchain:  sudo apt install gcc-arm-none-eabi   (or download from developer.arm.com)
CC      = arm-none-eabi-gcc
OBJCOPY = arm-none-eabi-objcopy
SIZE    = arm-none-eabi-size
CFLAGS  = -mcpu=cortex-m3 -mthumb -O1 -g -Wall -Wextra -std=c11 \
          -ffreestanding -fno-builtin -fno-tree-loop-distribute-patterns \
          -ffunction-sections -fdata-sections
LDFLAGS = -T linker.ld -nostdlib -nostartfiles -Wl,--gc-sections -Wl,-Map=firmware.map

all: firmware.bin
firmware.elf: main.c startup.c stm32f103.h linker.ld
	$(CC) $(CFLAGS) main.c startup.c $(LDFLAGS) -o $@
	$(SIZE) $@
firmware.bin: firmware.elf
	$(OBJCOPY) -O binary $< $@
# flash with an ST-Link:
flash: firmware.bin
	st-flash write firmware.bin 0x8000000
clean:
	rm -f firmware.elf firmware.bin firmware.map
