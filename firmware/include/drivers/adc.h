#ifndef GAUGEX_DRIVERS_ADC_H
#define GAUGEX_DRIVERS_ADC_H

#include <stdint.h>

void adc_init(void);
uint32_t adc_read_vsense_raw(void);

/* Convert the 12-bit sample to the 12 V rail voltage.
 * Divider values are owned by pcb/DESIGN.md; [VERIFY] before use. */
float adc_vsense_volts(uint32_t raw);

#endif /* GAUGEX_DRIVERS_ADC_H */
