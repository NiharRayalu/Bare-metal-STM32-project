/* startup.c - what runs BEFORE main(): vector table and Reset_Handler.
 * On reset the CPU reads the initial stack pointer from address 0 and the
 * reset vector from address 4, then jumps there. */
#include <stdint.h>

extern uint32_t _sidata, _sdata, _edata, _sbss, _ebss, _estack;
int main(void);

void Reset_Handler(void);
void Default_Handler(void) { for (;;) { } }

/* weak aliases: any handler you do not define falls back to Default_Handler */
void NMI_Handler(void)        __attribute__((weak, alias("Default_Handler")));
void HardFault_Handler(void)  __attribute__((weak, alias("Default_Handler")));
void MemManage_Handler(void)  __attribute__((weak, alias("Default_Handler")));
void BusFault_Handler(void)   __attribute__((weak, alias("Default_Handler")));
void UsageFault_Handler(void) __attribute__((weak, alias("Default_Handler")));
void SVC_Handler(void)        __attribute__((weak, alias("Default_Handler")));
void DebugMon_Handler(void)   __attribute__((weak, alias("Default_Handler")));
void PendSV_Handler(void)     __attribute__((weak, alias("Default_Handler")));
void SysTick_Handler(void)    __attribute__((weak, alias("Default_Handler")));
void DMA1_Channel1_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));

typedef void (*vector_t)(void);

/* Placed at the very start of flash by the linker script. */
__attribute__((section(".isr_vector"), used))
const vector_t vector_table[] = {
    (vector_t)(&_estack),          /*  0: initial stack pointer */
    Reset_Handler,                 /*  1 */
    NMI_Handler,                   /*  2 */
    HardFault_Handler,             /*  3 */
    MemManage_Handler,             /*  4 */
    BusFault_Handler,              /*  5 */
    UsageFault_Handler,            /*  6 */
    0, 0, 0, 0,                    /*  7-10 reserved */
    SVC_Handler,                   /* 11 */
    DebugMon_Handler,              /* 12 */
    0,                             /* 13 reserved */
    PendSV_Handler,                /* 14 */
    SysTick_Handler,               /* 15 */
    /* external interrupts (IRQ0...) */
    Default_Handler,               /* IRQ0  WWDG */
    Default_Handler,               /* IRQ1  PVD */
    Default_Handler,               /* IRQ2  TAMPER */
    Default_Handler,               /* IRQ3  RTC */
    Default_Handler,               /* IRQ4  FLASH */
    Default_Handler,               /* IRQ5  RCC */
    Default_Handler,               /* IRQ6  EXTI0 */
    Default_Handler,               /* IRQ7  EXTI1 */
    Default_Handler,               /* IRQ8  EXTI2 */
    Default_Handler,               /* IRQ9  EXTI3 */
    Default_Handler,               /* IRQ10 EXTI4 */
    DMA1_Channel1_IRQHandler,      /* IRQ11 DMA1 channel 1 */
};

void Reset_Handler(void)
{
    uint32_t *src = &_sidata, *dst = &_sdata;
    while (dst < &_edata) *dst++ = *src++;      /* copy initialised globals flash -> RAM */
    for (dst = &_sbss; dst < &_ebss; ) *dst++ = 0;  /* zero uninitialised globals */
    main();
    for (;;) { }
}
