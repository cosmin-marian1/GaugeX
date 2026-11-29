#include "drivers/clock.h"

#include <stddef.h>

static clock_src_t g_src = CLOCK_HSI_BENCH;

#if defined(GAUGEX_TARGET)

#include "stm32g4xx_ll_rcc.h"
#include "stm32g4xx_ll_system.h"
#include "stm32g4xx_ll_pwr.h"

extern uint32_t SystemCoreClock;

/* Bench: HSI 16 MHz, no PLL. 1 wait state = the reset default and safe in every
 * voltage range (RM0440 Table 9, p.98). */
static void clock_hsi_16(void)
{
    LL_FLASH_SetLatency(LL_FLASH_LATENCY_1);
    LL_RCC_HSI_Enable();
    while (LL_RCC_HSI_IsReady() != 1) {
    }
    LL_RCC_SetSysClkSource(LL_RCC_SYS_CLKSOURCE_HSI);
    while (LL_RCC_GetSysClkSource() != LL_RCC_SYS_CLKSOURCE_STATUS_HSI) {
    }
    LL_RCC_SetAHBPrescaler(LL_RCC_SYSCLK_DIV_1);
    LL_RCC_SetAPB1Prescaler(LL_RCC_APB1_DIV_1);
    LL_RCC_SetAPB2Prescaler(LL_RCC_APB2_DIV_1);
    SystemCoreClock = 16000000u;
}

/* Car: 8 MHz HSE -> PLLM=2 (4 MHz), PLLN=85 (340 MHz VCO), PLLR=2 (170 MHz).
 * Range 1 boost + 4 flash wait states: RM0440 Table 9 (p.98) gives 4 WS for
 * HCLK <= 170 MHz in VCORE Range 1 boost mode. */
static void clock_hse_170(void)
{
    LL_PWR_EnableRange1BoostMode();
    LL_FLASH_SetLatency(LL_FLASH_LATENCY_4);

    LL_RCC_HSE_Enable();
    while (LL_RCC_HSE_IsReady() != 1) {
    }

    LL_RCC_PLL_ConfigDomain_SYS(LL_RCC_PLLSOURCE_HSE,
                                LL_RCC_PLLM_DIV_2, 85u, LL_RCC_PLLR_DIV_2);
    LL_RCC_PLL_EnableDomain_SYS();
    LL_RCC_PLL_Enable();
    while (LL_RCC_PLL_IsReady() != 1) {
    }

    LL_RCC_SetAHBPrescaler(LL_RCC_SYSCLK_DIV_1);
    LL_RCC_SetAPB1Prescaler(LL_RCC_APB1_DIV_1);
    LL_RCC_SetAPB2Prescaler(LL_RCC_APB2_DIV_1);

    LL_RCC_SetSysClkSource(LL_RCC_SYS_CLKSOURCE_PLL);
    while (LL_RCC_GetSysClkSource() != LL_RCC_SYS_CLKSOURCE_STATUS_PLL) {
    }
    SystemCoreClock = 170000000u;
}

#else

/* Host build: no silicon. */

#endif

void clock_init(clock_src_t src)
{
    g_src = src;
#if defined(GAUGEX_TARGET)
    if (src == CLOCK_HSE_CAR) {
        clock_hse_170();
    } else {
        clock_hsi_16();
    }
#else
    (void)src;
#endif
}

void clock_get_freqs(clock_freqs_t *out)
{
    if (out == NULL) {
        return;
    }
    if (g_src == CLOCK_HSE_CAR) {
        out->sysclk_hz = 170000000u;
        out->pclk1_hz  = 170000000u;
        out->pclk2_hz  = 170000000u;
    } else {
        out->sysclk_hz = 16000000u;
        out->pclk1_hz  = 16000000u;
        out->pclk2_hz  = 16000000u;
    }
}
