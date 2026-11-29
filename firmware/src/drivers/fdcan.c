#include "drivers/fdcan.h"

#if defined(GAUGEX_TARGET)

#include "stm32g4xx_hal.h"
#include "stm32g4xx_ll_bus.h"
#include "stm32g4xx_ll_gpio.h"
#include "board_pins.h"

static FDCAN_HandleTypeDef hfdcan1;

void HAL_FDCAN_MspInit(FDCAN_HandleTypeDef *h)
{
    if (h->Instance != FDCAN1) {
        return;
    }
    LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOA);
    LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_FDCAN);

    LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_11, LL_GPIO_MODE_ALTERNATE);  /* RX */
    LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_12, LL_GPIO_MODE_ALTERNATE);  /* TX */
    LL_GPIO_SetAFPin_8_15(GPIOA, LL_GPIO_PIN_11, LL_GPIO_AF_9);
    LL_GPIO_SetAFPin_8_15(GPIOA, LL_GPIO_PIN_12, LL_GPIO_AF_9);
    LL_GPIO_SetPinSpeed(GPIOA, LL_GPIO_PIN_11, LL_GPIO_SPEED_FREQ_HIGH);
    LL_GPIO_SetPinSpeed(GPIOA, LL_GPIO_PIN_12, LL_GPIO_SPEED_FREQ_HIGH);
    LL_GPIO_SetPinOutputType(GPIOA, LL_GPIO_PIN_12, LL_GPIO_OUTPUT_PUSHPULL);
}

/*
 * Bit timing for 500 kbit/s from a 170 MHz kernel clock:
 *   170 MHz / 17 = 10 MHz; 10 MHz / (1 + 15 + 4) = 500 kbit/s. [VERIFY] RM0440.
 */
void fdcan_init(fdcan_mode_t mode)
{
    hfdcan1.Instance = FDCAN1;
    hfdcan1.Init.ClockDivider = FDCAN_CLOCK_DIV1;
    hfdcan1.Init.FrameFormat = FDCAN_FRAME_CLASSIC;

    switch (mode) {
    case FDCAN_LOOPBACK_INTERNAL: hfdcan1.Init.Mode = FDCAN_MODE_INTERNAL_LOOPBACK; break;
    case FDCAN_LOOPBACK_EXTERNAL: hfdcan1.Init.Mode = FDCAN_MODE_EXTERNAL_LOOPBACK; break;
    case FDCAN_NORMAL:            hfdcan1.Init.Mode = FDCAN_MODE_NORMAL; break;
    default:                      hfdcan1.Init.Mode = FDCAN_MODE_BUS_MONITORING; break;
    }

    hfdcan1.Init.AutoRetransmission = ENABLE;
    hfdcan1.Init.TransmitPause = DISABLE;
    hfdcan1.Init.ProtocolException = DISABLE;
    hfdcan1.Init.NominalPrescaler = 17;
    hfdcan1.Init.NominalSyncJumpWidth = 4;
    hfdcan1.Init.NominalTimeSeg1 = 15;
    hfdcan1.Init.NominalTimeSeg2 = 4;
    hfdcan1.Init.DataPrescaler = 17;
    hfdcan1.Init.DataSyncJumpWidth = 4;
    hfdcan1.Init.DataTimeSeg1 = 15;
    hfdcan1.Init.DataTimeSeg2 = 4;
    hfdcan1.Init.StdFiltersNbr = 1;
    hfdcan1.Init.ExtFiltersNbr = 0;
    hfdcan1.Init.TxFifoQueueMode = FDCAN_TX_FIFO_OPERATION;

    if (HAL_FDCAN_Init(&hfdcan1) != HAL_OK) {
        return;
    }

    FDCAN_FilterTypeDef filter = {0};
    filter.IdType = FDCAN_STANDARD_ID;
    filter.FilterIndex = 0;
    filter.FilterType = FDCAN_FILTER_MASK;
    filter.FilterConfig = FDCAN_FILTER_TO_RXFIFO0;
    filter.FilterID1 = 0;
    filter.FilterID2 = 0;
    (void)HAL_FDCAN_ConfigFilter(&hfdcan1, &filter);
    (void)HAL_FDCAN_ConfigGlobalFilter(&hfdcan1, FDCAN_ACCEPT_IN_RX_FIFO0,
                                       FDCAN_ACCEPT_IN_RX_FIFO0,
                                       FDCAN_REJECT_REMOTE, FDCAN_REJECT_REMOTE);
    (void)HAL_FDCAN_Start(&hfdcan1);
}

void fdcan_set_silent(bool silent)
{
    /* PB0 -> TCAN330G S; high = silent (power-up/detection state). */
    LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOB);
    LL_GPIO_SetPinMode(GPIOB, LL_GPIO_PIN_0, LL_GPIO_MODE_OUTPUT);
    if (silent) {
        LL_GPIO_SetOutputPin(GPIOB, LL_GPIO_PIN_0);
    } else {
        LL_GPIO_ResetOutputPin(GPIOB, LL_GPIO_PIN_0);
    }
}

bool fdcan_poll(can_frame_t *out)
{
    if (hfdcan1.Instance == 0) {
        return false;
    }
    if (HAL_FDCAN_GetRxFifoFillLevel(&hfdcan1, FDCAN_RX_FIFO0) == 0) {
        return false;
    }

    FDCAN_RxHeaderTypeDef hdr;
    uint8_t data[8];
    if (HAL_FDCAN_GetRxMessage(&hfdcan1, FDCAN_RX_FIFO0, &hdr, data) != HAL_OK) {
        return false;
    }

    out->id = hdr.Identifier;
    out->extended = (hdr.IdType == FDCAN_EXTENDED_ID);
    out->fd = (hdr.FDFormat == FDCAN_FD_CAN);
    out->dlc = (hdr.DataLength > 8u) ? 8u : (uint8_t)hdr.DataLength;
    for (uint8_t i = 0; i < out->dlc; i++) {
        out->data[i] = data[i];
    }
    return true;
}

#else

void fdcan_init(fdcan_mode_t mode)
{
    (void)mode;
}

void fdcan_set_silent(bool silent)
{
    (void)silent;
}

bool fdcan_poll(can_frame_t *out)
{
    (void)out;
    return false;
}

#endif
