/**
 ******************************************************************************
 * @file    main.c
 * @brief   06 ADC: single conversion (polling) + continuous mode (interrupt)
 *                  单次转换（轮询）+ 连续转换（中断）
 *
 * @target  STM32F103C8T6 (Blue Pill)
 *
 * Wiring / 接线:
 *   PA0 (ADC1_IN0) <- potentiometer wiper (ends to 3.3V and GND)
 *                     电位器中间抽头（两端分别接 3.3V 与 GND）
 *   USART1 PA9/PA10 -> printf output / printf 输出
 *
 * CubeMX  : RCC -> HSE = Crystal; USART1 = Asynchronous; ADC1 -> IN0 enabled.
 *           RCC -> HSE 选晶振；USART1 异步；ADC1 勾选 IN0。
 *
 * Try both modes / 两种模式:
 *   #define USE_INTERRUPT_MODE 0 -> polling demo / 轮询演示
 *   #define USE_INTERRUPT_MODE 1 -> interrupt demo (NVIC! / 中断演示，需开 NVIC)
 *     (interrupt mode also needs "ADC1 and ADC2 global interrupt" enabled
 *      in the CubeMX NVIC tab / 中断模式还需在 CubeMX NVIC 页勾选 ADC 全局中断)
 ******************************************************************************
 */

#include "stm32f1xx_hal.h"
#include <stdio.h>

#define USE_INTERRUPT_MODE 0 /* 0 = polling / 轮询, 1 = interrupt / 中断 */

ADC_HandleTypeDef hadc1;
UART_HandleTypeDef huart1;

static volatile uint16_t adc_raw_it;   /* latest value from ISR / 中断模式下的最新值 */
static volatile uint8_t  adc_ready_it; /* flag set by ISR / 中断置位标志 */

void SystemClock_Config(void);
static void MX_ADC1_Init(void);
static void MX_USART1_UART_Init(void);

int _write(int fd, char *ptr, int len) /* printf retarget / printf 重定向 */
{
  (void)fd;
  HAL_UART_Transmit(&huart1, (uint8_t *)ptr, (uint16_t)len, HAL_MAX_DELAY);
  return len;
}

int main(void)
{
  HAL_Init();
  SystemClock_Config();
  MX_USART1_UART_Init();
  MX_ADC1_Init();

  printf("\r\n=== 06 ADC demo / ADC 示例 ===\r\n");

  /* F1 ADC needs self-calibration after power-on / F1 的 ADC 上电后需要自校准 */
  if (HAL_ADCEx_Calibration_Start(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }
  printf("ADC calibrated. / ADC 校准完成。\r\n");

#if USE_INTERRUPT_MODE
  /* ---- Mode 2: continuous conversion, interrupt on every result ----
     连续转换，每次转换完成触发一次中断 */
  if (HAL_ADC_Start_IT(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }
  while (1)
  {
    if (adc_ready_it) /* print only when a new sample arrived / 有新采样才打印 */
    {
      adc_ready_it = 0;
      printf("raw=%4u  voltage=%.2f V\r\n", adc_raw_it, adc_raw_it * 3.3f / 4095.0f);
    }
  }
#else
  /* ---- Mode 1: software trigger + poll for completion ----
     软件触发 + 轮询等待转换完成 */
  while (1)
  {
    HAL_ADC_Start(&hadc1);                              /* start one conversion / 启动一次转换 */
    if (HAL_ADC_PollForConversion(&hadc1, 100) == HAL_OK)
    {
      uint16_t raw = (uint16_t)HAL_ADC_GetValue(&hadc1); /* 0..4095 (12-bit) */
      printf("raw=%4u  voltage=%.2f V\r\n", raw, raw * 3.3f / 4095.0f);
    }
    HAL_ADC_Stop(&hadc1);
    HAL_Delay(500);
  }
#endif
}

#if USE_INTERRUPT_MODE
/* Conversion-complete callback: just store the value and set a flag —
   keep ISRs short (no printf inside!). / 转换完成回调：只存值、置标志，
   中断里不要做耗时操作（不要 printf）！ */
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{
  if (hadc->Instance == ADC1)
  {
    adc_raw_it = (uint16_t)HAL_ADC_GetValue(hadc);
    adc_ready_it = 1;
  }
}
#endif

static void MX_ADC1_Init(void)
{
  ADC_ChannelConfTypeDef sConfig = {0};
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  /* Clocks / 时钟：ADC1、GPIOA，并设置 ADC 时钟分频 */
  __HAL_RCC_ADC1_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();

  /* ADC clock = PCLK2 / 6 = 72/6 = 12 MHz (must be <= 14 MHz)
     ADC 时钟 = 72MHz / 6 = 12MHz（不得超过 14MHz） */
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADC;
  PeriphClkInit.AdcClockSelection = RCC_ADCPCLK2_DIV6;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }

  /* PA0 = ADC1_IN0: analog input (no pull) / 模拟输入，无上下拉 */
  GPIO_InitStruct.Pin = GPIO_PIN_0;
  GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  hadc1.Instance = ADC1;
  hadc1.Init.ScanConvMode = ADC_SCAN_DISABLE;          /* single channel / 单通道 */
  hadc1.Init.ContinuousConvMode = ENABLE;              /* free-running / 连续转换 */
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;    /* software trigger / 软件触发 */
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.NbrOfConversion = 1;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /* Channel 0, rank 1, 55.5 cycles sampling (good for a potentiometer)
     通道 0，序列 1，采样时间 55.5 周期（对电位器足够） */
  sConfig.Channel = ADC_CHANNEL_0;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLETIME_55CYCLES_5;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

#if USE_INTERRUPT_MODE
  /* NVIC — also enable it in the .ioc so stm32f1xx_it.c gets
     ADC1_2_IRQHandler calling HAL_ADC_IRQHandler(&hadc1).
     同时在 .ioc 中使能，让 stm32f1xx_it.c 生成调用
     HAL_ADC_IRQHandler(&hadc1) 的 ADC1_2_IRQHandler。 */
  HAL_NVIC_SetPriority(ADC1_2_IRQn, 1, 0);
  HAL_NVIC_EnableIRQ(ADC1_2_IRQn);
#endif
}

static void MX_USART1_UART_Init(void) /* printf channel / printf 输出通道 */
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  __HAL_RCC_USART1_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();

  GPIO_InitStruct.Pin = GPIO_PIN_9;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  GPIO_InitStruct.Pin = GPIO_PIN_10;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  huart1.Instance = USART1;
  huart1.Init.BaudRate = 115200;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart1) != HAL_OK)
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
