#ifndef GAUGEX_BOARD_PINS_H
#define GAUGEX_BOARD_PINS_H

/*
 * Single place the firmware reads pin / port / AF numbers from.
 *
 * Design owner: pcb/DESIGN.md §5 (pin allocation).  AF numbers verified
 * against DS12288 Rev 6 Table 13 (printed pp. 73-79) and audited in
 * pcb/review/pins_names.md §2.
 *
 * A parity check (firmware/tools/check_pins.py) compares this header against
 * the KiCad netlist export so the two cannot drift silently.
 *
 * Port encoding: 'A'..'H' = GPIOA..GPIOH, 'C' collides with GPIO C but the
 * letter form is only used in comments; the numeric PORT_N below is what code
 * uses.  PORT_N: 0=A, 1=B, 2=C.
 */

#include <stdint.h>

/* ---- SPI display panels (pcb/DESIGN.md §5) ---------------------------- */

/* Display 1 - SPI1 */
#define DISP1_SCK_PORT      0u  /* PA */
#define DISP1_SCK_PIN       5u
#define DISP1_SCK_AF        5u
#define DISP1_MOSI_PORT     0u  /* PA */
#define DISP1_MOSI_PIN      7u
#define DISP1_MOSI_AF       5u
#define DISP1_CS_PORT       0u  /* PA */
#define DISP1_CS_PIN        4u
#define DISP1_DC_PORT       0u  /* PA */
#define DISP1_DC_PIN        3u

/* Display 2 - SPI2 */
#define DISP2_SCK_PORT      1u  /* PB */
#define DISP2_SCK_PIN       13u
#define DISP2_SCK_AF        5u
#define DISP2_MOSI_PORT     1u  /* PB */
#define DISP2_MOSI_PIN      15u
#define DISP2_MOSI_AF       5u
#define DISP2_CS_PORT       1u  /* PB */
#define DISP2_CS_PIN        12u
#define DISP2_DC_PORT       1u  /* PB */
#define DISP2_DC_PIN        14u

/* Display 3 - SPI3 (PB3 is also SWO; debug is SWD-only) */
#define DISP3_SCK_PORT      1u  /* PB */
#define DISP3_SCK_PIN       3u
#define DISP3_SCK_AF        6u
#define DISP3_MOSI_PORT     1u  /* PB */
#define DISP3_MOSI_PIN      5u
#define DISP3_MOSI_AF       6u
#define DISP3_CS_PORT       1u  /* PB */
#define DISP3_CS_PIN        6u
#define DISP3_DC_PORT       1u  /* PB */
#define DISP3_DC_PIN        7u

/* Display reset, shared by all three panels */
#define DISP_RST_PORT       0u  /* PA */
#define DISP_RST_PIN        2u

/* ---- CAN -------------------------------------------------------------- */

#define CAN_RX_PORT         0u  /* PA11, FDCAN1_RX */
#define CAN_RX_PIN          11u
#define CAN_RX_AF           9u
#define CAN_TX_PORT         0u  /* PA12, FDCAN1_TX */
#define CAN_TX_PIN          12u
#define CAN_TX_AF           9u
#define CAN_SILENT_PORT     1u  /* PB0 -> TCAN330G S; high = silent */
#define CAN_SILENT_PIN      0u

/* ---- Buttons / analog ------------------------------------------------- */

#define BTN1_PORT           1u  /* PB1, EXTI */
#define BTN1_PIN            1u
#define BTN2_PORT           1u  /* PB2, EXTI */
#define BTN2_PIN            2u

#define VSENSE_PORT         0u  /* PA1 = ADC1_IN2, 12 V divider */
#define VSENSE_PIN          1u
#define VSENSE_ADC_CHANNEL  2u

/* ---- Misc ------------------------------------------------------------- */

#define USART1_TX_PORT      0u  /* PA9, AF7, test pad */
#define USART1_TX_PIN       9u
#define USART1_TX_AF        7u
#define USART1_RX_PORT      0u  /* PA10, AF7, test pad */
#define USART1_RX_PIN       10u
#define USART1_RX_AF        7u

#define LED_PORT            1u  /* PB9 */
#define LED_PIN             9u

#define BOOT0_PORT          1u  /* PB8 */
#define BOOT0_PIN           8u

#define SWDIO_PORT          0u  /* PA13, AF0 */
#define SWDIO_PIN           13u
#define SWDCLK_PORT         0u  /* PA14, AF0 */
#define SWDCLK_PIN          14u

#endif /* GAUGEX_BOARD_PINS_H */
