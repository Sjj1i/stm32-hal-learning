/**
 ******************************************************************************
 * @file    main.c
 * @brief   01 GPIO: LED blink + button polling
 *                  LED 闪烁 + 按键轮询
 *
 * @target  STM32F103C8T6 (Blue Pill)
 *
 * Wiring / 接线:
 *   LED    : PC13 — onboard, active LOW (low = ON) / 板载，低电平点亮
 *   Button : PA0  — one side to 3.3V, internal pull-down / 一端接 3.3V，使用内部下拉
 *
 * CubeMX  : only RCC -> HSE = Crystal is needed; GPIO is configured in code.
 *           只需设置 RCC -> HSE 为晶振；GPIO 全部在代码中配置。
 ******************************************************************************
 */

#include "stm32f1xx_hal.h"

#define LED_PIN   GPIO_PIN_13
#define LED_PORT  GPIOC
#define BTN_PIN   GPIO_PIN_0
#define BTN_PORT  GPIOA

void SystemClock_Config(void);
static void MX_GPIO_Init(void);

int main(void)
{
  HAL_Init();
  SystemClock_Config();
  MX_GPIO_Init();

  while (1)
  {
    /* Button pressed -> fast blink, released -> slow blink
       按键按下 -> 快闪，松开 -> 慢闪 */
    if (HAL_GPIO_ReadPin(BTN_PORT, BTN_PIN) == GPIO_PIN_SET)
    {
      HAL_GPIO_TogglePin(LED_PORT, LED_PIN);
      HAL_Delay(100); /* 100 ms -> fast / 快闪 */
    }
    else
    {
      HAL_GPIO_TogglePin(LED_PORT, LED_PIN);
      HAL_Delay(500); /* 500 ms -> slow / 慢闪 */
    }
  }
}

/**
 * @brief GPIO initialization / GPIO 初始化
 * @note  CubeIDE normally puts clock enable + pin setup into
 *        stm32f1xx_hal_msp.c (HAL_GPIO_MspInit); we keep everything
 *        in one file for clarity.
 *        CubeIDE 通常把时钟使能和引脚配置放在 stm32f1xx_hal_msp.c，
 *        这里为了便于阅读集中在 main.c 中。
 */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* 1. Enable GPIO port clocks FIRST / 第一步：使能 GPIO 端口时钟 */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();

  /* 2. LED pin: push-pull output, default HIGH = LED off
     LED 引脚：推挽输出，默认高电平 = 灯灭 */
  HAL_GPIO_WritePin(LED_PORT, LED_PIN, GPIO_PIN_SET);
  GPIO_InitStruct.Pin = LED_PIN;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;   /* push-pull output / 推挽输出 */
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;  /* 2 MHz is enough for LED / LED 用低速即可 */
  HAL_GPIO_Init(LED_PORT, &GPIO_InitStruct);

  /* 3. Button pin: input with pull-down (press -> reads 1)
     按键引脚：下拉输入（按下读到 1） */
  GPIO_InitStruct.Pin = BTN_PIN;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLDOWN;
  HAL_GPIO_Init(BTN_PORT, &GPIO_InitStruct);
}

/* Same as 00_template / 与 00_template 相同: HSE 8MHz -> PLL x9 -> 72MHz */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK |
                                RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;
  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

void Error_Handler(void)
{
  __disable_irq();
  while (1)
  {
  }
}
