/**
 ******************************************************************************
 * @file    main.c
 * @brief   09 RTC: calendar (set/get time+date) + alarm interrupt
 *                  RTC 日历（设置/读取时间日期）+ 闹钟中断
 *
 * @target  STM32F103C8T6 (Blue Pill, needs the 32.768 kHz LSE crystal)
 *          Blue Pill 板载 32.768kHz 低速晶振
 *
 * Wiring / 接线: USART1 PA9/PA10 -> printf output / printf 输出
 *
 * CubeMX  : RCC -> HSE = Crystal AND LSE = Crystal;
 *           USART1 = Asynchronous; RTC -> Activate Clock Source + Alarm A;
 *           NVIC tab -> enable "RTC alarm interrupt".
 *           RCC -> HSE 与 LSE 都选晶振；USART1 异步；
 *           RTC 使能时钟源与闹钟 A；NVIC 页勾选 RTC alarm 中断。
 *
 * F1 note / F1 说明: the F1 RTC is just a 32-bit second counter — the DATE is
 * kept by the HAL driver in software (hrtc->DateToUpdate). Always call
 * HAL_RTC_GetTime() BEFORE HAL_RTC_GetDate()!
 * F1 的 RTC 只是一个 32 位秒计数器——日期由 HAL 驱动用软件维护
 * （hrtc->DateToUpdate）。务必先调用 HAL_RTC_GetTime() 再调用 HAL_RTC_GetDate()！
 ******************************************************************************
 */

#include "stm32f1xx_hal.h"
#include <stdio.h>

RTC_HandleTypeDef hrtc;
UART_HandleTypeDef huart1;

static volatile uint8_t alarm_fired = 0; /* set by alarm ISR / 闹钟中断置位 */

void SystemClock_Config(void);
static void MX_RTC_Init(void);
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
  MX_RTC_Init();

  printf("\r\n=== 09 RTC demo / RTC 示例 ===\r\n");

  /* 1. Set date and time once (edit to your current date / 改成当前日期时间) */
  RTC_DateTypeDef sDate = {0};
  sDate.WeekDay = RTC_WEEKDAY_MONDAY;
  sDate.Year = 24;                 /* 2024 */
  sDate.Month = RTC_MONTH_JANUARY;
  sDate.Date = 1;
  if (HAL_RTC_SetDate(&hrtc, &sDate, RTC_FORMAT_BIN) != HAL_OK)
  {
    Error_Handler();
  }

  RTC_TimeTypeDef sTime = {0};
  sTime.Hours = 23;
  sTime.Minutes = 59;
  sTime.Seconds = 50;              /* start 10 s before midnight / 从午夜前 10 秒开始 */
  if (HAL_RTC_SetTime(&hrtc, &sTime, RTC_FORMAT_BIN) != HAL_OK)
  {
    Error_Handler();
  }

  /* 2. Alarm 20 s later (00:00:10) with interrupt / 20 秒后（00:00:10）闹钟中断 */
  RTC_AlarmTypeDef sAlarm = {0};
  sAlarm.AlarmTime.Hours = 0;
  sAlarm.AlarmTime.Minutes = 0;
  sAlarm.AlarmTime.Seconds = 10;
  sAlarm.Alarm = RTC_ALARM_A;
  if (HAL_RTC_SetAlarm_IT(&hrtc, &sAlarm, RTC_FORMAT_BIN) != HAL_OK)
  {
    Error_Handler();
  }
  printf("RTC set to 2024-01-01 23:59:50, alarm at 00:00:10.\r\n");
  printf("RTC 已设为 2024-01-01 23:59:50，闹钟定于 00:00:10。\r\n");

  /* 3. Print date+time once per second / 每秒打印一次日期时间 */
  RTC_TimeTypeDef now;
  RTC_DateTypeDef today;
  uint8_t last_sec = 0xFF;

  while (1)
  {
    HAL_RTC_GetTime(&hrtc, &now, RTC_FORMAT_BIN);      /* read time FIRST / 先读时间 */
    if (now.Seconds != last_sec)
    {
      last_sec = now.Seconds;
      HAL_RTC_GetDate(&hrtc, &today, RTC_FORMAT_BIN);  /* then date / 再读日期 */
      printf("20%02d-%02d-%02d %02d:%02d:%02d\r\n",
             today.Year, today.Month, today.Date,
             now.Hours, now.Minutes, now.Seconds);
    }

    if (alarm_fired) /* flag from alarm ISR / 闹钟中断设置的标志 */
    {
      alarm_fired = 0;
      printf(">>> RTC ALARM fired! / RTC 闹钟触发！<<<\r\n");
    }
  }
}

/* Alarm A callback: keep it short — just set a flag / 闹钟回调：只置标志 */
void HAL_RTC_AlarmAEventCallback(RTC_HandleTypeDef *hrtc_arg)
{
  (void)hrtc_arg;
  alarm_fired = 1;
}

static void MX_RTC_Init(void)
{
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  /* Route LSE (32.768 kHz) to the RTC / 把 LSE（32.768kHz）接到 RTC */
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_RTC;
  PeriphClkInit.RTCClockSelection = RCC_RTCCLKSOURCE_LSE;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }

  __HAL_RCC_RTC_ENABLE(); /* RTC peripheral clock / RTC 外设时钟 */

  /* RTC_AUTO_1_SECOND: HAL computes the prescaler for a 1 Hz tick / 自动计算 1Hz 分频 */
  hrtc.Instance = RTC;
  hrtc.Init.AsynchPrediv = RTC_AUTO_1_SECOND;
  hrtc.Init.OutPut = RTC_OUTPUTSOURCE_NONE;
  if (HAL_RTC_Init(&hrtc) != HAL_OK)
  {
    Error_Handler();
  }
  HAL_RTC_WaitForSynchro(&hrtc); /* wait until RTC registers are synced / 等待寄存器同步 */

  /* NVIC — also enable "RTC alarm interrupt" in the .ioc NVIC tab so
     stm32f1xx_it.c gets RTC_Alarm_IRQHandler calling HAL_RTC_AlarmIRQHandler(&hrtc).
     同时要在 .ioc 的 NVIC 页勾选 RTC alarm 中断，CubeIDE 才会生成
     调用 HAL_RTC_AlarmIRQHandler(&hrtc) 的 RTC_Alarm_IRQHandler。 */
  HAL_NVIC_SetPriority(RTC_Alarm_IRQn, 1, 0);
  HAL_NVIC_EnableIRQ(RTC_Alarm_IRQn);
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

/**
 * @brief  Same 72 MHz config as 00_template, PLUS the LSE for the RTC.
 *         与 00_template 相同的 72MHz 配置，另外为 RTC 打开 LSE。
 */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /* RTC lives in the backup domain: enable PWR/BKP clocks and unlock it.
     RTC 位于备份域：先开 PWR/BKP 时钟并解除写保护。 */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_RCC_BKP_CLK_ENABLE();
  HAL_PWR_EnableBkUpAccess();

  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE | RCC_OSCILLATORTYPE_LSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.LSEState = RCC_LSE_ON;   /* 32.768 kHz crystal / 32.768kHz 晶振 */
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
