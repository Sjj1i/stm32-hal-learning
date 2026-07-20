/**
 ******************************************************************************
 * @file    main.c
 * @brief   00 Template: minimal STM32 HAL project skeleton
 *                     最小 STM32 HAL 工程模板
 *
 * @target  STM32F103C8T6 (Blue Pill)
 *
 * @note    How to use / 使用方法:
 *          1. Create a CubeIDE project for STM32F103C8Tx
 *             (RCC -> HSE = Crystal/Ceramic Resonator, Blue Pill has 8 MHz).
 *             新建 STM32F103C8Tx 工程（RCC -> HSE 选晶振，Blue Pill 为 8MHz）。
 *          2. Replace the generated Core/Src/main.c with this file.
 *             用本文件覆盖生成的 Core/Src/main.c。
 *          3. Build & flash. / 编译并烧录。
 *
 *          All other modules in this repo follow the same pattern:
 *          HAL_Init -> SystemClock_Config -> peripheral init -> main loop.
 *          本仓库所有模块都遵循同样的结构：
 *          HAL_Init -> 系统时钟配置 -> 外设初始化 -> 主循环。
 ******************************************************************************
 */

#include "stm32f1xx_hal.h"

void SystemClock_Config(void);

int main(void)
{
  HAL_Init();           /* Init HAL library + 1 ms SysTick / 初始化 HAL 库与 1ms SysTick */
  SystemClock_Config(); /* Configure 72 MHz system clock / 配置 72MHz 系统时钟 */

  /* ---- Add peripheral initialization here / 在这里添加外设初始化 ---- */

  while (1)
  {
    /* ---- Add your application code here / 在这里添加你的应用代码 ---- */
  }
}

/**
 * @brief  System clock configuration / 系统时钟配置
 *         HSE 8 MHz -> PLL x9 -> SYSCLK 72 MHz
 *         AHB = 72 MHz, APB1 = 36 MHz (max allowed), APB2 = 72 MHz
 * @note   Change RCC_OscInitStruct/PLL fields to use a different clock scheme.
 *         如需其他时钟方案，修改 RCC_OscInitStruct/PLL 相关字段即可。
 */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /* Turn on HSE and PLL / 打开 HSE 与 PLL */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9; /* 8 MHz x 9 = 72 MHz */
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /* Select PLL as system clock and set bus prescalers / 选择 PLL 作为系统时钟并设置总线分频 */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK |
                                RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;  /* HCLK  = 72 MHz */
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;   /* PCLK1 = 36 MHz */
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;   /* PCLK2 = 72 MHz */
  /* At 72 MHz flash needs 2 wait states / 72MHz 时 Flash 需要 2 个等待周期 */
  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
 * @brief  Fatal error hook: freeze here so a debugger can inspect the state.
 *         致命错误处理：停在此处，便于调试器检查现场。
 */
void Error_Handler(void)
{
  __disable_irq();
  while (1)
  {
  }
}
