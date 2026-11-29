/* Minimal Cortex-M4 startup for the A0 size probe. Not a complete BSP. */
#include <stdint.h>

extern uint32_t _estack;
extern uint32_t _sidata, _sdata, _edata, _sbss, _ebss;

int main(void);

void Reset_Handler(void)
{
    uint32_t *src = &_sidata;
    uint32_t *dst = &_sdata;
    while (dst < &_edata) *dst++ = *src++;
    for (uint32_t *b = &_sbss; b < &_ebss; ) *b++ = 0;
    main();
    for (;;) { }
}

void Default_Handler(void)
{
    for (;;) { }
}

__attribute__((section(".isr_vector"), used))
void (* const g_vectors[])(void) = {
    (void (*)(void)) & _estack,   /* initial SP */
    Reset_Handler,
    Default_Handler,              /* NMI */
    Default_Handler,              /* HardFault */
    Default_Handler,              /* MemManage */
    Default_Handler,              /* BusFault */
    Default_Handler,              /* UsageFault */
};
