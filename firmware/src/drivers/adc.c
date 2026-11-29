#include "drivers/adc.h"

/*
 * TODO(LL): ADC1_IN2 on PA1, 12-bit, VSENSE divider.
 * Divider (R6/R7) is owned by pcb/DESIGN.md; [VERIFY] the values before use.
 */
void adc_init(void)
{
}

uint32_t adc_read_vsense_raw(void)
{
    return 0u;   /* TODO(LL) */
}

float adc_vsense_volts(uint32_t raw)
{
    const float vref = 3.3f;
    const float ratio = (100.0f + 15.0f) / 15.0f;  /* R6/R7 [VERIFY] DESIGN */
    return (float)raw * vref / 4095.0f * ratio;
}
