/* main.c - bare-metal DMA + interrupt test framework for STM32F103 (no HAL, no libc).
 *
 * Runs memory-to-memory DMA transfers on DMA1 channel 1, checks results and
 * interrupt behaviour, and prints PASS/FAIL per test over USART1 (PA9, 115200 8N1).
 * LED on PC13 (Blue Pill, active low): solid ON = all passed, fast blink = failure.
 */
#include <stdint.h>
#include "stm32f103.h"

/* ------------------------------------------------------------------ */
/* Shared state, written by interrupt handlers -> must be volatile      */
/* ------------------------------------------------------------------ */
static volatile uint32_t ms_ticks;
static volatile uint32_t dma_done;
static volatile uint32_t dma_err;

void SysTick_Handler(void)
{
    ms_ticks++;
}

void DMA1_Channel1_IRQHandler(void)
{
    uint32_t isr = DMA1_ISR;
    if (isr & DMA_ISR_TEIF1) dma_err  = 1;
    if (isr & DMA_ISR_TCIF1) dma_done = 1;
    DMA1_IFCR = DMA_IFCR_CGIF1;          /* clear flags, otherwise the IRQ re-fires forever */
}

/* ------------------------------------------------------------------ */
/* Low-level drivers                                                    */
/* ------------------------------------------------------------------ */
static void systick_init(void)
{
    SYST_RVR = 8000u - 1u;               /* 8 MHz HSI / 8000 = 1 kHz -> 1 ms tick */
    SYST_CVR = 0;
    SYST_CSR = 0x7u;                     /* enable | tick interrupt | core clock */
}

static void delay_ms(uint32_t n)
{
    uint32_t t0 = ms_ticks;
    while ((ms_ticks - t0) < n) { }
}

static void uart_init(void)
{
    RCC_APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_USART1EN;
    GPIOA_CRH = (GPIOA_CRH & ~(0xFu << 4)) | (0xBu << 4);   /* PA9: alt-function push-pull, 50 MHz */
    USART1_BRR = 69u;                    /* 8 MHz / 115200 = 69.4 */
    USART1_CR1 = USART_CR1_UE | USART_CR1_TE;
}

static void uart_putc(char c)
{
    while (!(USART1_SR & USART_SR_TXE)) { }
    USART1_DR = (uint32_t)c;
}

static void uart_puts(const char *s)
{
    while (*s) uart_putc(*s++);
}

static void uart_putdec(uint32_t v)
{
    char buf[11];
    int i = 0;
    if (v == 0) { uart_putc('0'); return; }
    while (v) { buf[i++] = (char)('0' + v % 10u); v /= 10u; }
    while (i) uart_putc(buf[--i]);
}

static void led_init(void)
{
    RCC_APB2ENR |= RCC_APB2ENR_IOPCEN;
    GPIOC_CRH = (GPIOC_CRH & ~(0xFu << 20)) | (0x2u << 20);  /* PC13: output push-pull, 2 MHz */
    GPIOC_ODR |= (1u << 13);                                  /* LED off (active low) */
}

/* ------------------------------------------------------------------ */
/* DMA driver (memory-to-memory, channel 1)                             */
/* ------------------------------------------------------------------ */
#define SZ_8   (DMA_CCR_PSIZE_8  | DMA_CCR_MSIZE_8)
#define SZ_32  (DMA_CCR_PSIZE_32 | DMA_CCR_MSIZE_32)

/* In mem-to-mem mode (DIR=0) the DMA reads from CPAR and writes to CMAR. */
static void dma_run(const void *src, void *dst, uint32_t count, uint32_t size_bits, int irq_on)
{
    dma_done = 0;
    dma_err  = 0;

    DMA1_CCR1 &= ~DMA_CCR_EN;                       /* channel must be disabled to configure */
    DMA1_IFCR  = DMA_IFCR_CGIF1;                    /* clear stale flags */
    DMA1_CPAR1  = (uint32_t)(uintptr_t)src;
    DMA1_CMAR1  = (uint32_t)(uintptr_t)dst;
    DMA1_CNDTR1 = count;                            /* number of items, not bytes */
    DMA1_CCR1   = DMA_CCR_MEM2MEM | DMA_CCR_PINC | DMA_CCR_MINC | size_bits
                | (irq_on ? (DMA_CCR_TCIE | DMA_CCR_TEIE) : 0u);
    DMA1_CCR1  |= DMA_CCR_EN;                       /* go */
}

/* returns 0 = done, -1 = timeout, -2 = DMA transfer error */
static int dma_wait(uint32_t timeout_ms)
{
    uint32_t t0 = ms_ticks;
    while (!dma_done && !dma_err) {
        if ((ms_ticks - t0) > timeout_ms) return -1;
    }
    return dma_err ? -2 : 0;
}

/* ------------------------------------------------------------------ */
/* Tests: each returns 0 for pass, or a non-zero code saying what failed */
/* ------------------------------------------------------------------ */
static uint32_t src32[64], dst32[64];
static uint8_t  src8[16],  dst8[16];

static int t_word_copy(void)
{
    for (uint32_t i = 0; i < 64; i++) { src32[i] = 0xA5A50000u + i; dst32[i] = 0; }
    dma_run(src32, dst32, 64, SZ_32, 1);
    if (dma_wait(10) != 0) return 1;                 /* no completion interrupt */
    for (uint32_t i = 0; i < 64; i++)
        if (dst32[i] != src32[i]) return 2;          /* wrong data */
    return 0;
}

static int t_count_reaches_zero(void)
{
    for (uint32_t i = 0; i < 64; i++) { src32[i] = i; dst32[i] = 0xFFFFFFFFu; }
    dma_run(src32, dst32, 64, SZ_32, 1);
    if (dma_wait(10) != 0) return 1;
    if (DMA1_CNDTR1 != 0) return 2;                  /* hardware counted down to 0 */
    return 0;
}

static int t_byte_copy_with_guard(void)
{
    for (uint32_t i = 0; i < 16; i++) { src8[i] = (uint8_t)(0x30u + i); dst8[i] = 0xAAu; }
    dma_run(src8, dst8, 10, SZ_8, 1);                /* copy only 10 of 16 bytes */
    if (dma_wait(10) != 0) return 1;
    for (uint32_t i = 0; i < 10; i++)
        if (dst8[i] != src8[i]) return 2;
    for (uint32_t i = 10; i < 16; i++)
        if (dst8[i] != 0xAAu) return 3;              /* DMA wrote past the end */
    return 0;
}

static int t_irq_masked(void)
{
    for (uint32_t i = 0; i < 64; i++) { src32[i] = i; dst32[i] = 0; }
    dma_run(src32, dst32, 64, SZ_32, 0);             /* TCIE = 0: interrupt masked */
    delay_ms(2);
    if (!(DMA1_ISR & DMA_ISR_TCIF1)) return 1;       /* flag must still be set in hardware */
    if (dma_done) return 2;                          /* ...but the handler must NOT have run */
    DMA1_IFCR = DMA_IFCR_CGIF1;
    return 0;
}

static int t_channel_reuse(void)
{
    for (int round = 0; round < 3; round++) {        /* same channel, three times in a row */
        for (uint32_t i = 0; i < 64; i++) {
            src32[i] = (uint32_t)round * 0x1000u + i;
            dst32[i] = 0;
        }
        dma_run(src32, dst32, 64, SZ_32, 1);
        if (dma_wait(10) != 0) return 1 + round * 10;
        for (uint32_t i = 0; i < 64; i++)
            if (dst32[i] != src32[i]) return 2 + round * 10;
    }
    return 0;
}

static int t_systick_rate(void)
{
    uint32_t t0 = ms_ticks;
    delay_ms(5);
    uint32_t d = ms_ticks - t0;
    return (d >= 5u && d <= 7u) ? 0 : 1;
}

struct test_case { const char *name; int (*fn)(void); };

static const struct test_case tests[] = {
    { "systick_rate",          t_systick_rate },
    { "dma_word_copy",         t_word_copy },
    { "dma_count_reaches_0",   t_count_reaches_zero },
    { "dma_byte_copy_guard",   t_byte_copy_with_guard },
    { "dma_irq_masked",        t_irq_masked },
    { "dma_channel_reuse",     t_channel_reuse },
};
#define NUM_TESTS (sizeof(tests) / sizeof(tests[0]))

int main(void)
{
    uint32_t passed = 0;

    RCC_AHBENR |= RCC_AHBENR_DMA1EN;                 /* clock the DMA peripheral */
    led_init();
    uart_init();
    systick_init();
    NVIC_ISER0 = (1u << DMA1_CH1_IRQn);              /* let the CPU take DMA1 ch1 interrupts */

    uart_puts("\r\n=== STM32F103 bare-metal DMA/IRQ tests ===\r\n");
    for (uint32_t i = 0; i < NUM_TESTS; i++) {
        int rc = tests[i].fn();
        if (rc == 0) {
            passed++;
            uart_puts("PASS  ");
            uart_puts(tests[i].name);
            uart_puts("\r\n");
        } else {
            uart_puts("FAIL  ");
            uart_puts(tests[i].name);
            uart_puts("  code=");
            uart_putdec((uint32_t)rc);
            uart_puts("\r\n");
        }
    }
    uart_putdec(passed); uart_putc('/'); uart_putdec((uint32_t)NUM_TESTS);
    uart_puts(" passed\r\n");

    if (passed == NUM_TESTS) {
        GPIOC_ODR &= ~(1u << 13);                    /* LED solid ON */
        for (;;) { }
    }
    for (;;) {                                       /* fast blink = failure */
        GPIOC_ODR ^= (1u << 13);
        delay_ms(100);
    }
}
