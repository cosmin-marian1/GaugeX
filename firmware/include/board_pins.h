#ifndef GAUGEX_BOARD_PINS_H
#define GAUGEX_BOARD_PINS_H

/*
 * Single place the firmware reads pin / port / AF numbers from.
 *
 * Design owner: pcb/DESIGN.md §5 (pin allocation).  AF numbers verified
 * against DS12288 Rev 6 Table 13 (printed pp. 73-79) and audited in
 * pcb/review/pins_names.md §2.
 *
 * `_PAD` is the UFQFPN48 pad (U1 pin) from DS12288 pin definitions; the parity
 * check (firmware/tools/check_pins.py) compares `_PAD` against the KiCad netlist
 * and `_PORT/_PIN` against the pad->port/pin table, so neither can drift.
 *
 * PORT_N: 0 = GPIOA, 1 = GPIOB, 2 = GPIOC.
 */

#include <stdint.h>

/* ---- Display 1 - SPI1 -------------------------------------------------- */
#define DISP1_SCK_PORT      0u
#define DISP1_SCK_PIN       5u
#define DISP1_SCK_AF        5u
#define DISP1_SCK_PAD       13u
#define DISP1_MOSI_PORT     0u
#define DISP1_MOSI_PIN      7u
#define DISP1_MOSI_AF       5u
#define DISP1_MOSI_PAD      15u
#define DISP1_CS_PORT       0u
#define DISP1_CS_PIN        4u
#define DISP1_CS_PAD        12u
#define DISP1_DC_PORT       0u
#define DISP1_DC_PIN        3u
#define DISP1_DC_PAD        11u

/* ---- Display 2 - SPI2 -------------------------------------------------- */
#define DISP2_SCK_PORT      1u
#define DISP2_SCK_PIN       13u
#define DISP2_SCK_AF        5u
#define DISP2_SCK_PAD       26u
#define DISP2_MOSI_PORT     1u
#define DISP2_MOSI_PIN      15u
#define DISP2_MOSI_AF       5u
#define DISP2_MOSI_PAD      28u
#define DISP2_CS_PORT       1u
#define DISP2_CS_PIN        12u
#define DISP2_CS_PAD        25u
#define DISP2_DC_PORT       1u
#define DISP2_DC_PIN        14u
#define DISP2_DC_PAD        27u

/* ---- Display 3 - SPI3 (PB3 is also SWO; debug is SWD-only) ------------- */
#define DISP3_SCK_PORT      1u
#define DISP3_SCK_PIN       3u
#define DISP3_SCK_AF        6u
#define DISP3_SCK_PAD       41u
#define DISP3_MOSI_PORT     1u
#define DISP3_MOSI_PIN      5u
#define DISP3_MOSI_AF       6u
#define DISP3_MOSI_PAD      43u
#define DISP3_CS_PORT       1u
#define DISP3_CS_PIN        6u
#define DISP3_CS_PAD        44u
#define DISP3_DC_PORT       1u
#define DISP3_DC_PIN        7u
#define DISP3_DC_PAD        45u

/* ---- Display reset (shared by all three) ------------------------------- */
#define DISP_RST_PORT       0u
#define DISP_RST_PIN        2u
#define DISP_RST_PAD        10u

/* ---- CAN (FDCAN1 + TCAN330G) ------------------------------------------ */
#define CAN_RX_PORT         0u
#define CAN_RX_PIN          11u
#define CAN_RX_AF           9u
#define CAN_RX_PAD          33u
#define CAN_TX_PORT         0u
#define CAN_TX_PIN          12u
#define CAN_TX_AF           9u
#define CAN_TX_PAD          34u
#define CAN_SILENT_PORT     1u
#define CAN_SILENT_PIN      0u
#define CAN_SILENT_PAD      17u

/* ---- Buttons / analog -------------------------------------------------- */
#define BTN1_PORT           1u
#define BTN1_PIN            1u
#define BTN1_PAD            18u
#define BTN2_PORT           1u
#define BTN2_PIN            2u
#define BTN2_PAD            19u
#define VSENSE_PORT         0u
#define VSENSE_PIN          1u
#define VSENSE_ADC_CHANNEL  2u
#define VSENSE_PAD          9u

/* ---- Misc -------------------------------------------------------------- */
#define USART1_TX_PORT      0u
#define USART1_TX_PIN       9u
#define USART1_TX_AF        7u
#define USART1_TX_PAD       31u
#define USART1_RX_PORT      0u
#define USART1_RX_PIN       10u
#define USART1_RX_AF        7u
#define USART1_RX_PAD       32u
#define LED_PORT            1u
#define LED_PIN             9u
#define LED_PAD             47u
#define BOOT0_PORT          1u
#define BOOT0_PIN           8u
#define BOOT0_PAD           46u
#define SWDIO_PORT          0u
#define SWDIO_PIN           13u
#define SWDIO_PAD           36u
#define SWDCLK_PORT         0u
#define SWDCLK_PIN          14u
#define SWDCLK_PAD          37u

#endif /* GAUGEX_BOARD_PINS_H */
