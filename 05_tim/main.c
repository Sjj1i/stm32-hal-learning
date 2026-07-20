/**
 ******************************************************************************
 * @file    main.c
 * @brief   05 TIM: PWM breathing LED (TIM3 CH1) + output-compare toggle (CH2)
 *                  PWM 呼吸灯（TIM3 CH1）+ 输出比较翻转（CH2）
 *
 * @target  STM32F103C8T6 (Blue Pill)
 *
 * Wiring / 接线:
 *   PA6 (TIM3_CH1) -> LED + 330R -> GND   (breathing / 呼吸灯)
 *   PA7 (TIM3_CH2) -> LED + 330R -> GND   (1 Hz hardware toggle / 1Hz 硬件翻转)
 *
 * CubeMX  : RCC -> HSE = Crystal; TIM3 -> Clock Source = Internal Clock,
 *           CH1 = PWM Generation, CH2 = Output Compare. No NVIC needed.
 *           RCC -> HSE 选晶振；TIM3 内部时钟，CH1 PWM 输出，CH2 输出比较。
 *           无需开中断。
 *
 * Timing math / 定时计算:
 *   TIM3 is on APB1: 36 MHz x2 = 72 MHz timer clock / TIM3 时钟为 72MHz
 *   PSC = 72-1  -> 1 MHz counter (1 us tick) / 计数频率 1MHz
 *   ARR = 1000-1 -> PWM period 1 kHz / PWM 频率 1kHz
 *   CCR1 = 0..1000 -> duty 0..100% / 占空比 0~100%
 ******************************************************************************
 */

#include "stm32f1xx_hal.h"

TIM_HandleTypeDef htim3;

void SystemClock_Config(void);
static void MX_TIM3_Init(void);

int main(void)
{
  HAL_Init();
  SystemClock_Config();
  MX_TIM3_Init();

  /* Start PWM on CH1 / 启动 CH1 的 PWM 输出 */
  if (HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  /* Start output-compare toggle on CH2: hardware blinks PA7 with zero CPU
     启动 CH2 输出比较翻转：PA7 完全由硬件闪烁，不占用 CPU */
  if (HAL_TIM_OC_Start(&htim3, TIM_CHANNEL_2) != HAL_OK)
  {
    Error_Handler();
  }

  uint16_t duty = 0;
  int8_t step = 1;

  while (1)
  {
    /* Breathing: ramp duty 0 -> 1000 -> 0 / 呼吸效果：占空比 0 -> 1000 -> 0 */
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, duty);
    duty += step;
    if (duty == 0 || duty >= 1000)
    {
      step = -step; /* reverse direction at both ends / 到达两端后换向 */
    }
    HAL_Delay(1);
  }
}

static void MX_TIM3_Init(void)
{
  TIM_OC_InitTypeDef sConfigOC = {0};
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* Clocks / 时钟 */
  __HAL_RCC_TIM3_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();

  /* PA6 (CH1), PA7 (CH2): alternate-function push-pull / 复用推挽输出 */
  GPIO_InitStruct.Pin = GPIO_PIN_6 | GPIO_PIN_7;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /* Time base: 72 MHz / 72 = 1 MHz counter, period 1000 -> 1 kHz
     时基：72MHz / 72 = 1MHz 计数，周期 1000 -> 1kHz */
  htim3.Instance = TIM3;
  htim3.Init.Prescaler = 72 - 1;
  htim3.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim3.Init.Period = 1000 - 1;
  htim3.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim3.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_PWM_Init(&htim3) != HAL_OK)
  {
    Error_Handler();
  }

  /* CH1: PWM mode 1 (active while CNT < CCR1) / PWM 模式 1（CNT < CCR1 时为有效电平） */
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0; /* start with 0% duty / 初始占空比 0 */
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(&htim3, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }

  /* CH2: toggle on match. Pulse = 500 -> toggles every 500 counts after start;
     combined with the 1 kHz period the visible result is a steady blink.
     CH2：匹配时翻转。Pulse = 500 -> 每周期到达 500 时翻转一次，
     可见效果为稳定闪烁，全程无需 CPU 参与。 */
  sConfigOC.OCMode = TIM_OCMODE_TOGGLE;
  sConfigOC.Pulse = 500;
  if (HAL_TIM_OC_ConfigChannel(&htim3, &sConfigOC, TIM_CHANNEL_2) != HAL_OK)
  {
    Error_Handler();
  }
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
