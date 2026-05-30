#include "bms.h"
#include "can_bus.h"
#include "uart_log.h"
#include "stm32g4xx_hal.h"
#include <stdlib.h>

volatile BmsState bms_state = {0};

static inline uint16_t rd_u16_le(const uint8_t *p)
{
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

static void decode_basic1(const uint8_t *d)
{
    bms_state.cable_connected     = (d[0] >> 0) & 1;
    bms_state.charging            = (d[0] >> 1) & 1;
    bms_state.power_shortage      = (d[0] >> 2) & 1;
    bms_state.ready               = (d[0] >> 3) & 1;
    bms_state.discharge_contactor = (d[0] >> 4) & 1;
    bms_state.charge_contactor    = (d[0] >> 5) & 1;
    bms_state.soc_pct             = d[1];
    bms_state.pack_current_dA     = (int16_t)((int32_t)rd_u16_le(&d[2]) - 5000);
    bms_state.pack_voltage_dV     = rd_u16_le(&d[4]);
    bms_state.fault_level         = d[6];
    bms_state.fault_code          = d[7];
    bms_state.last_basic1_ms      = HAL_GetTick();
}

static void decode_basic2(const uint8_t *d)
{
    bms_state.cell_max_mV       = rd_u16_le(&d[0]);
    bms_state.cell_min_mV       = rd_u16_le(&d[2]);
    bms_state.temp_max_C        = (int16_t)d[4] - 40;
    bms_state.temp_min_C        = (int16_t)d[5] - 40;
    bms_state.max_discharge_dA  = rd_u16_le(&d[6]);
    bms_state.last_basic2_ms    = HAL_GetTick();
}

void bms_handle_frame(uint32_t ext_id, const uint8_t *data, uint8_t dlc)
{
    if ((ext_id & 0xFFu) != ANT_BMS_SA) return;
    bms_state.last_rx_ms = HAL_GetTick();

    const uint8_t pf = (uint8_t)(ext_id >> 16);

    switch (pf) {
    case 0xFF:
        if (dlc >= 8) decode_basic1(data);
        break;
    case 0xFE:
        if (dlc >= 8) decode_basic2(data);
        break;
    default:
        // Cell- and temperature-detail frames land here. We'll wire those in
        // when we need per-cell visibility; the basic-info pair already gives
        // us pack-level metrics + high/low cell.
        if (pf >= ANT_BMS_PF_CELLS_FIRST && pf <= ANT_BMS_PF_CELLS_LAST) {
            // TODO: per-cell array
        } else if (pf >= ANT_BMS_PF_TEMPS_FIRST && pf <= ANT_BMS_PF_TEMPS_LAST) {
            // TODO: per-probe array
        } else {
            can_stats.last_unknown_id = ext_id;
        }
        break;
    }
}

void bms_print_state(void)
{
    if (bms_state.last_rx_ms == 0) {
        log_printf("BMS: no frames yet (rx=%lu drop=%lu)\r\n",
                   (unsigned long)can_stats.frames_received,
                   (unsigned long)can_stats.frames_dropped);
        return;
    }

    uint32_t now    = HAL_GetTick();
    uint32_t age1   = now - bms_state.last_basic1_ms;
    uint32_t age2   = now - bms_state.last_basic2_ms;
    int      cur_dA = bms_state.pack_current_dA;
    int      v_dV   = bms_state.pack_voltage_dV;

    log_printf(
        "BMS rx=%lu drop=%lu  "
        "B1[%lums]: SOC=%u%% V=%d.%dV I=%d.%dA fault=L%u/%u  "
        "B2[%lums]: cell=%u..%umV dT=%d..%dC Imax=%u.%dA\r\n",
        (unsigned long)can_stats.frames_received,
        (unsigned long)can_stats.frames_dropped,
        (unsigned long)age1,
        bms_state.soc_pct,
        v_dV / 10, v_dV % 10,
        cur_dA / 10, abs(cur_dA % 10),
        bms_state.fault_level, bms_state.fault_code,
        (unsigned long)age2,
        bms_state.cell_min_mV, bms_state.cell_max_mV,
        bms_state.temp_min_C, bms_state.temp_max_C,
        bms_state.max_discharge_dA / 10,
        bms_state.max_discharge_dA % 10);
}
