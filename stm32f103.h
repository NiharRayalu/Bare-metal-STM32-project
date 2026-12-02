/* stm32f103.h - minimal register definitions written by hand from RM0008.
 * No vendor headers, no HAL: every peripheral is just a memory address. */
#ifndef STM32F103_H
#define STM32F103_H
#include <stdint.h>

#define REG32(addr) (*(volatile uint32_t *)(addr))

/* ---- RCC (clocks) ---- */
#define RCC_BASE       0x40021000u
#define RCC_AHBENR     REG32(RCC_BASE + 0x14)
#define RCC_APB2ENR    REG32(RCC_BASE + 0x18)
#define RCC_AHBENR_DMA1EN    (1u << 0)
#define RCC_APB2ENR_IOPAEN   (1u << 2)
#define RCC_APB2ENR_IOPCEN   (1u << 4)
#define RCC_APB2ENR_USART1EN (1u << 14)

/* ---- GPIO ---- */
#define GPIOA_BASE     0x40010800u
#define GPIOA_CRH      REG32(GPIOA_BASE + 0x04)
#define GPIOC_BASE     0x40011000u
#define GPIOC_CRH      REG32(GPIOC_BASE + 0x04)
#define GPIOC_ODR      REG32(GPIOC_BASE + 0x0C)

/* ---- USART1 ---- */
#define USART1_BASE    0x40013800u
#define USART1_SR      REG32(USART1_BASE + 0x00)
#define USART1_DR      REG32(USART1_BASE + 0x04)
#define USART1_BRR     REG32(USART1_BASE + 0x08)
#define USART1_CR1     REG32(USART1_BASE + 0x0C)
#define USART_SR_TXE   (1u << 7)
#define USART_SR_TC    (1u << 6)
#define USART_CR1_TE   (1u << 3)
#define USART_CR1_UE   (1u << 13)

/* ---- DMA1 channel 1 ---- */
#define DMA1_BASE      0x40020000u
#define DMA1_ISR       REG32(DMA1_BASE + 0x00)
#define DMA1_IFCR      REG32(DMA1_BASE + 0x04)
#define DMA1_CCR1      REG32(DMA1_BASE + 0x08)
#define DMA1_CNDTR1    REG32(DMA1_BASE + 0x0C)
#define DMA1_CPAR1     REG32(DMA1_BASE + 0x10)
#define DMA1_CMAR1     REG32(DMA1_BASE + 0x14)
#define DMA_ISR_TCIF1  (1u << 1)
#define DMA_ISR_TEIF1  (1u << 3)
#define DMA_IFCR_CGIF1 (1u << 0)           /* clears TC, HT and TE flags of ch1 */
#define DMA_CCR_EN       (1u << 0)
#define DMA_CCR_TCIE     (1u << 1)
#define DMA_CCR_TEIE     (1u << 3)
#define DMA_CCR_PINC     (1u << 6)
#define DMA_CCR_MINC     (1u << 7)
#define DMA_CCR_PSIZE_8  (0u << 8)
#define DMA_CCR_PSIZE_32 (2u << 8)
#define DMA_CCR_MSIZE_8  (0u << 10)
#define DMA_CCR_MSIZE_32 (2u << 10)
#define DMA_CCR_MEM2MEM  (1u << 14)

/* ---- NVIC / SysTick (Cortex-M3 core) ---- */
#define NVIC_ISER0     REG32(0xE000E100u)
#define DMA1_CH1_IRQn  11u
#define SYST_CSR       REG32(0xE000E010u)
#define SYST_RVR       REG32(0xE000E014u)
#define SYST_CVR       REG32(0xE000E018u)

#endif
