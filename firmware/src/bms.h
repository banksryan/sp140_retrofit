#pragma once

#include <stdint.h>
#include <stdbool.h>

// ANT BMS extended CAN IDs (29-bit). All BMS-sourced frames have SA = 0xF4.
#define ANT_BMS_SA              0xF4u
#define ANT_BMS_ID_BASIC1       0x18FF28F4u  // status, SOC, current, pack V, fault
#define ANT_BMS_ID_BASIC2       0x18FE28F4u  // **cell high/low mV, temp range, I_max**

// Cell-detail PF range 0xC8..0xF8 (each frame carries 4 cells).
#define ANT_BMS_PF_CELLS_FIRST  0xC8u
#define ANT_BMS_PF_CELLS_LAST   0xF8u

// Temperature-detail PF range 0xB4..0xC6 (each frame carries 8 probes).
#define ANT_BMS_PF_TEMPS_FIRST  0xB4u
#define ANT_BMS_PF_TEMPS_LAST   0xC6u

typedef struct {
    // Set non-zero by any BMS frame, so age = now - last_rx_ms tells us
    // if the BMS has gone silent.
    uint32_t last_rx_ms;

    // From Basic Info 1 (0x18FF28F4)
    uint32_t last_basic1_ms;
    bool     cable_connected;
    bool     charging;
    bool     power_shortage;
    bool     ready;
    bool     discharge_contactor;
    bool     charge_contactor;
    uint8_t  soc_pct;            // 0..100
    int16_t  pack_current_dA;    // deci-amps; negative = charging
    uint16_t pack_voltage_dV;    // deci-volts (0.1 V/bit)
    uint8_t  fault_level;        // 0..3
    uint8_t  fault_code;

    // From Basic Info 2 (0x18FE28F4)
    uint32_t last_basic2_ms;
    uint16_t cell_max_mV;
    uint16_t cell_min_mV;
    int16_t  temp_max_C;         // already offset-corrected
    int16_t  temp_min_C;
    uint16_t max_discharge_dA;
} BmsState;

extern volatile BmsState bms_state;

void bms_handle_frame(uint32_t ext_id, const uint8_t *data, uint8_t dlc);
void bms_print_state(void);
