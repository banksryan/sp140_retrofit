#include "can_bus.h"
#include "clock.h"
#include "bms.h"

FDCAN_HandleTypeDef hfdcan1;
volatile CanStats can_stats = {0};

// FDCAN1 bit timing for 250 kbps from PCLK1 = 144 MHz.
//   144e6 / (Prescaler * (1 + NTSEG1 + NTSEG2)) = 250e3
//   Prescaler = 24, NTSEG1 = 18 TQ, NTSEG2 = 5 TQ → 24 TQ/bit, SP at 19/24 ≈ 79%.
// SJW = 5 TQ. Comfortable margin for the BMS's clock tolerance.

void CAN_Init(void)
{
    __HAL_RCC_FDCAN_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();

    // PB8 = FDCAN1_RX (AF9), PB9 = FDCAN1_TX (AF9).
    // Note: PB8 is also LD2 on the Nucleo — using FDCAN means no user LED.
    GPIO_InitTypeDef gpio = {0};
    gpio.Pin       = GPIO_PIN_8 | GPIO_PIN_9;
    gpio.Mode      = GPIO_MODE_AF_PP;
    gpio.Pull      = GPIO_NOPULL;
    gpio.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
    gpio.Alternate = GPIO_AF9_FDCAN1;
    HAL_GPIO_Init(GPIOB, &gpio);

    hfdcan1.Instance                  = FDCAN1;
    hfdcan1.Init.ClockDivider         = FDCAN_CLOCK_DIV1;
    hfdcan1.Init.FrameFormat          = FDCAN_FRAME_CLASSIC;  // plain CAN 2.0
    hfdcan1.Init.Mode                 = FDCAN_MODE_NORMAL;
    hfdcan1.Init.AutoRetransmission   = ENABLE;
    hfdcan1.Init.TransmitPause        = DISABLE;
    hfdcan1.Init.ProtocolException    = DISABLE;
    hfdcan1.Init.NominalPrescaler     = 24;
    hfdcan1.Init.NominalSyncJumpWidth = 5;
    hfdcan1.Init.NominalTimeSeg1      = 18;
    hfdcan1.Init.NominalTimeSeg2      = 5;
    // Data-phase timing isn't used in classic mode but must be valid:
    hfdcan1.Init.DataPrescaler        = 1;
    hfdcan1.Init.DataSyncJumpWidth    = 1;
    hfdcan1.Init.DataTimeSeg1         = 1;
    hfdcan1.Init.DataTimeSeg2         = 1;
    hfdcan1.Init.StdFiltersNbr        = 0;
    hfdcan1.Init.ExtFiltersNbr        = 1;
    hfdcan1.Init.TxFifoQueueMode      = FDCAN_TX_FIFO_OPERATION;
    if (HAL_FDCAN_Init(&hfdcan1) != HAL_OK) Error_Handler();

    // Filter: extended-ID mask matching SA (low 8 bits) = 0xF4.
    // FilterID1 is the id, FilterID2 is the mask in MASK mode.
    FDCAN_FilterTypeDef filt = {0};
    filt.IdType       = FDCAN_EXTENDED_ID;
    filt.FilterIndex  = 0;
    filt.FilterType   = FDCAN_FILTER_MASK;
    filt.FilterConfig = FDCAN_FILTER_TO_RXFIFO0;
    filt.FilterID1    = 0x000000F4u;  // ID
    filt.FilterID2    = 0x000000FFu;  // mask: only SA byte matters
    if (HAL_FDCAN_ConfigFilter(&hfdcan1, &filt) != HAL_OK) Error_Handler();

    // Reject everything that doesn't match the filter above (incl. all
    // standard IDs — we only want extended frames from the BMS).
    if (HAL_FDCAN_ConfigGlobalFilter(&hfdcan1,
            FDCAN_REJECT, FDCAN_REJECT,
            FDCAN_FILTER_REMOTE, FDCAN_FILTER_REMOTE) != HAL_OK) {
        Error_Handler();
    }

    HAL_NVIC_SetPriority(FDCAN1_IT0_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(FDCAN1_IT0_IRQn);

    if (HAL_FDCAN_ActivateNotification(&hfdcan1,
            FDCAN_IT_RX_FIFO0_NEW_MESSAGE
          | FDCAN_IT_RX_FIFO0_MESSAGE_LOST
          | FDCAN_IT_RX_FIFO0_FULL,
            0) != HAL_OK) {
        Error_Handler();
    }

    if (HAL_FDCAN_Start(&hfdcan1) != HAL_OK) Error_Handler();
}

// Called from the FIFO0 interrupt. Drain everything, dispatch to bms decoder.
void HAL_FDCAN_RxFifo0Callback(FDCAN_HandleTypeDef *hfdcan, uint32_t RxFifo0ITs)
{
    if (RxFifo0ITs & (FDCAN_IT_RX_FIFO0_MESSAGE_LOST | FDCAN_IT_RX_FIFO0_FULL)) {
        can_stats.frames_dropped++;
    }
    if (!(RxFifo0ITs & FDCAN_IT_RX_FIFO0_NEW_MESSAGE)) return;

    FDCAN_RxHeaderTypeDef hdr;
    uint8_t data[8];

    while (HAL_FDCAN_GetRxFifoFillLevel(hfdcan, FDCAN_RX_FIFO0) > 0) {
        if (HAL_FDCAN_GetRxMessage(hfdcan, FDCAN_RX_FIFO0, &hdr, data) != HAL_OK) {
            can_stats.frames_dropped++;
            return;
        }
        if (hdr.IdType != FDCAN_EXTENDED_ID) {
            can_stats.frames_dropped++;
            continue;
        }
        // For classic frames the DLC encoding maps directly: byte count = DataLength >> 16.
        const uint8_t dlc = (uint8_t)(hdr.DataLength >> 16);
        can_stats.frames_received++;
        bms_handle_frame(hdr.Identifier, data, dlc);
    }
}
