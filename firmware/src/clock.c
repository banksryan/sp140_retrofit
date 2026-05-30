#include "clock.h"
#include "stm32g4xx_hal.h"

// HSI16 → PLL → 144 MHz SYSCLK. AHB = APB1 = APB2 = 144 MHz.
//   VCO_in  = 16 MHz / M=4 = 4 MHz
//   VCO_out = 4 MHz * N=72 = 288 MHz
//   SYSCLK  = VCO_out / R=2 = 144 MHz
//   PLLQ    = VCO_out / 6   = 48 MHz   (USB-ready for future native CDC)
//
// 144 MHz keeps us inside Range 1 normal (no boost), needs 4 flash wait states.
// FDCAN clock source = PCLK1 = 144 MHz; see can_bus.c for the 250 kbps timing.
void SystemClock_Config(void)
{
    HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1);

    RCC_OscInitTypeDef osc = {0};
    osc.OscillatorType      = RCC_OSCILLATORTYPE_HSI;
    osc.HSIState            = RCC_HSI_ON;
    osc.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
    osc.PLL.PLLState        = RCC_PLL_ON;
    osc.PLL.PLLSource       = RCC_PLLSOURCE_HSI;
    osc.PLL.PLLM            = RCC_PLLM_DIV4;
    osc.PLL.PLLN            = 72;
    osc.PLL.PLLP            = RCC_PLLP_DIV2;
    osc.PLL.PLLQ            = RCC_PLLQ_DIV6;
    osc.PLL.PLLR            = RCC_PLLR_DIV2;
    if (HAL_RCC_OscConfig(&osc) != HAL_OK) Error_Handler();

    RCC_ClkInitTypeDef clk = {0};
    clk.ClockType      = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
                       | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    clk.SYSCLKSource   = RCC_SYSCLKSOURCE_PLLCLK;
    clk.AHBCLKDivider  = RCC_SYSCLK_DIV1;
    clk.APB1CLKDivider = RCC_HCLK_DIV1;
    clk.APB2CLKDivider = RCC_HCLK_DIV1;
    if (HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_4) != HAL_OK) Error_Handler();

    // FDCAN1 clock: pick PCLK1 (144 MHz). Default on reset is HSE, which
    // doesn't exist on the Nucleo-G431KB (X1 is unpopulated), so we MUST set
    // this explicitly or FDCAN will sit on a dead clock.
    RCC_PeriphCLKInitTypeDef pcfg = {0};
    pcfg.PeriphClockSelection = RCC_PERIPHCLK_FDCAN;
    pcfg.FdcanClockSelection  = RCC_FDCANCLKSOURCE_PCLK1;
    if (HAL_RCCEx_PeriphCLKConfig(&pcfg) != HAL_OK) Error_Handler();
}

void Error_Handler(void)
{
    __disable_irq();
    while (1) { /* halt — attach debugger to see the trap */ }
}
