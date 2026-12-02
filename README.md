# Bare-metal STM32F103 DMA + interrupt test framework (no HAL, no libc)

Register-level C firmware for an STM32F103C8 ("Blue Pill"). It brings the chip up
from reset with its own startup code and linker script, then runs a small
no-OS test framework that exercises DMA and interrupts and reports over UART.

## Files
- `startup.c`    - vector table + Reset_Handler (copies .data, zeroes .bss, calls main)
- `linker.ld`    - memory map (flash at 0x08000000, RAM at 0x20000000)
- `stm32f103.h`  - hand-written register definitions (from RM0008)
- `main.c`       - UART/SysTick/DMA drivers, ISRs, 6 tests, test runner
- `Makefile`     - arm-none-eabi-gcc build, `make flash` for ST-Link

## What is tested
| Test | Checks |
|------|--------|
| systick_rate | 1 ms SysTick interrupt tick is correct |
| dma_word_copy | 64-word memory-to-memory copy, data identical, completion IRQ fires |
| dma_count_reaches_0 | DMA transfer counter register counts down to 0 |
| dma_byte_copy_guard | byte-size transfer; bytes after the end are untouched |
| dma_irq_masked | with TCIE=0 the hardware flag is set but the ISR does not run |
| dma_channel_reuse | same channel re-armed 3 times in a row |

## Build
    make            # produces firmware.bin

## Flash and run
- ST-Link: `make flash` (needs stlink-tools), or use STM32CubeProgrammer.
- USB-UART adapter only: set BOOT0=1, wire adapter TX->PA10, RX->PA9, GND, then
  `stm32flash -w firmware.bin -v -g 0x0 /dev/ttyUSB0`, then set BOOT0=0 and reset.
- Serial monitor: connect adapter RX to PA9, 115200 8N1.

Expected output:
    === STM32F103 bare-metal DMA/IRQ tests ===
    PASS  systick_rate
    ...
    6/6 passed
LED on PC13 stays on if everything passes, blinks fast on failure.

## Status
Written against the RM0008 reference manual and syntax-checked; not yet run on hardware.
