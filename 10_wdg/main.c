/**
 ******************************************************************************
 * @file    main.c
 * @brief   10 WDG: independent watchdog (IWDG) refresh + deliberate hang demo
 *                  独立看门狗（IWDG）喂狗 + 故意死机演示
 *
 * @target  STM32F103C8T6 (Blue Pill)
 *
 * Wiring / 接线: USART1 PA9/PA10 -> printf output / printf 输出
 *                LED PC13 (onboard / 板载)
 *
 * CubeMX  : RCC -> HSE = Crystal; USART1 = Asynchronous; IWDG -> Activated.
 *           RCC -> HSE 选晶振；USART1 异步；IWDG 勾选激活。
 *
 * Demo flow / 演示流程:
 *   1. Boot: print WHY the last reset happened (reset flags).
 *      启动：打印上次复位原因（复位标志）。
 *   2. Feed the watchdog every 500 ms for 10 rounds -> all fine.
 *      每 500ms 喂狗，共 10 轮——一切正常。
 *   3. Simulate a hang (stop feeding) -> IWDG resets the MCU after ~6.5 s.
 *      模拟死机（停止喂狗）-> 约 6.5 秒后 IWDG 复位单片机。
 *   4. Back to step 1 — now the flag says "IWDG reset". / 回到第 1 步——
 *      这次标志位显示"看门狗复位"。
 ******************************************************************************
 */

#include "stm32f1xx_hal.h"
#include <stdio.h>

IWDG_HandleTypeDef hiwdg;
UART_HandleTypeDef huart1;

#define LED_PIN  GPIO_PIN_13
#define LED_PORT GPIOC

void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_IWDG_Init(void);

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
  MX_GPIO_Init();
  MX_USART1_UART_Init();

  printf("\r\n=== 10 IWDG demo / 独立看门狗示例 ===\r\n");

  /* 1. Why did we boot? Check and clear the reset flags.
     我们为什么启动？检查并清除复位标志。 */
  if (__HAL_RCC_GET_FLAG(RCC_FLAG_IWDGRST) != RESET)
  {
    printf("Last reset: caused by IWDG (hang detected!) / 上次复位：IWDG 看门狗复位（检测到死机！）\r\n");
  }
  else if (__HAL_RCC_GET_FLAG(RCC_FLAG_PORRST) != RESET)
  {
    printf("Last reset: power-on / pin reset / 上次复位：上电或复位引脚\r\n");
  }
  __HAL_RCC_CLEAR_RESET_FLAGS();

  /* 2. Start the watchdog / 启动看门狗 */
  MX_IWDG_Init();
  printf("IWDG started, timeout ~6.5 s. Feeding every 500 ms...\r\n");
  printf("看门狗已启动，超时约 6.5 秒。每 500ms 喂狗……\r\n");

  /* 3. Ten healthy rounds: blink + feed / 10 轮正常运行：闪灯 + 喂狗 */
  for (uint32_t round = 1; round <= 10; round++)
  {
    HAL_IWDG_Refresh(&hiwdg); /* feed the dog / 喂狗 */
    HAL_GPIO_TogglePin(LED_PORT, LED_PIN);
    printf("round %lu: watchdog fed / 第 %lu 轮：已喂狗\r\n", round);
    HAL_Delay(500);
  }

  /* 4. Simulate a crash: busy loop WITHOUT feeding.
     模拟死机：进入死循环，不再喂狗。
     The LED keeps blinking fast (CPU alive) but no refresh happens —
     after ~6.5 s the IWDG resets the chip anyway. That is the point:
     the watchdog catches SOFTWARE hangs, not just dead CPUs.
     LED 仍在快速闪烁（CPU 活着）但没人喂狗——约 6.5 秒后 IWDG
     照样复位芯片。这正是看门狗的意义：它抓的是软件跑飞，而不是 CPU 停振。 */
  printf("Simulating hang: no more feeding! / 模拟死机：停止喂狗！\r\n");
  while (1)
  {
    HAL_GPIO_TogglePin(LED_PORT, LED_PIN);
    HAL_Delay(50); /* fast blink = "hung" / 快闪表示“死机中” */
    /* no HAL_IWDG_Refresh() here -> reset in ~6.5 s / 不喂狗 -> 约 6.5 秒后复位 */
  }
}

/**
 * @brief IWDG configuration / 独立看门狗配置
 *        LSI ~40 kHz / 64 = 625 Hz counter; reload 4095 -> 4095/625 ≈ 6.55 s
 *        LSI 约 40kHz / 64 = 625Hz 计数；重装载 4095 -> 约 6.55 秒超时
 * @note  IWDG runs on the internal LSI — it works even if HSE fails,
 *        and once started it CANNOT be stopped (only refreshed).
 *        IWDG 使用内部 LSI——即使 HSE 失效也能工作；
 *        一旦启动就无法停止，只能不断喂狗。
 */
static void MX_IWDG_Init(void)
{
  hiwdg.Instance = IWDG;
  hiwdg.Init.Prescaler = IWDG_PRESCALER_64;
  hiwdg.Init.Reload = 4095;
  if (HAL_IWDG_Init(&hiwdg) != HAL_OK)
  {
    Error_Handler();
  }
}

static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  __HAL_RCC_GPIOC_CLK_ENABLE();

  HAL_GPIO_WritePin(LED_PORT, LED_PIN, GPIO_PIN_SET);
  GPIO_InitStruct.Pin = LED_PIN;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LED_PORT, &GPIO_InitStruct);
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
