/**
 ******************************************************************************
 * @file    main.c
 * @brief   02 UART: printf retarget + interrupt RX echo
 *                  printf 重定向 + 中断接收回显
 *
 * @target  STM32F103C8T6 (Blue Pill)
 *
 * Wiring / 接线 (USB-TTL adapter / USB 转串口模块):
 *   PA9  (TX) -> RX of adapter / 接模块的 RX
 *   PA10 (RX) -> TX of adapter / 接模块的 TX
 *   GND       -> GND (common ground! / 必须共地)
 *   115200 8N1
 *
 * CubeMX  : RCC -> HSE = Crystal; enable USART1 = Asynchronous;
 *           NVIC tab -> enable "USART1 global interrupt".
 *           RCC -> HSE 选晶振；USART1 设为异步模式；
 *           NVIC 页勾选 USART1 全局中断。
 ******************************************************************************
 */

#include "stm32f1xx_hal.h"
#include <stdio.h>

UART_HandleTypeDef huart1;

static uint8_t rx_byte; /* 1-byte buffer for interrupt RX / 中断接收的单字节缓冲 */

void SystemClock_Config(void);
static void MX_USART1_UART_Init(void);

int main(void)
{
  HAL_Init();
  SystemClock_Config();
  MX_USART1_UART_Init();

  printf("\r\n=== 02 UART demo / 串口示例 ===\r\n");
  printf("printf retarget works! / printf 重定向成功！\r\n");
  printf("Type a character, it will be echoed. / 输入字符将会被回显。\r\n");

  /* Arm interrupt-based receive for 1 byte / 启动 1 字节的中断接收 */
  HAL_UART_Receive_IT(&huart1, &rx_byte, 1);

  uint32_t counter = 0;
  while (1)
  {
    printf("tick %lu\r\n", counter++); /* heartbeat print / 每秒打印一次心跳 */
    HAL_Delay(1000);
  }
}

/**
 * @brief  printf retarget for GCC/newlib (CubeIDE) / GCC 环境下的 printf 重定向
 * @note   Keil MDK: retarget fputc() instead. / Keil MDK 请改为重定向 fputc()。
 */
int _write(int fd, char *ptr, int len)
{
  (void)fd;
  HAL_UART_Transmit(&huart1, (uint8_t *)ptr, (uint16_t)len, HAL_MAX_DELAY);
  return len;
}

/**
 * @brief  RX complete callback (called from USART1_IRQHandler via HAL).
 *         接收完成回调（由 USART1_IRQHandler 经 HAL 调用）。
 *         Echo the byte and re-arm reception. / 回显该字节并重新启动接收。
 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
  if (huart->Instance == USART1)
  {
    HAL_UART_Transmit(&huart1, &rx_byte, 1, 100); /* echo / 回显 */
    HAL_UART_Receive_IT(&huart1, &rx_byte, 1);    /* re-arm / 重新启动中断接收 */
  }
}

static void MX_USART1_UART_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* 1. Clocks / 时钟：USART1 与 GPIOA */
  __HAL_RCC_USART1_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();

  /* 2. PA9 (TX): alternate-function push-pull / PA9 发送：复用推挽输出 */
  GPIO_InitStruct.Pin = GPIO_PIN_9;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /* 3. PA10 (RX): floating input / PA10 接收：浮空输入 */
  GPIO_InitStruct.Pin = GPIO_PIN_10;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /* 4. UART parameters: 115200 8N1 / 串口参数：115200 8N1 */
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

  /* 5. NVIC / 中断优先级与使能
     IMPORTANT: CubeIDE generates USART1_IRQHandler in stm32f1xx_it.c only
     when "USART1 global interrupt" is enabled in the .ioc NVIC tab; that
     handler must call HAL_UART_IRQHandler(&huart1).
     重要：只有在 .ioc 的 NVIC 页勾选 USART1 全局中断后，CubeIDE 才会在
     stm32f1xx_it.c 中生成 USART1_IRQHandler，其中必须调用
     HAL_UART_IRQHandler(&huart1)。 */
  HAL_NVIC_SetPriority(USART1_IRQn, 1, 0);
  HAL_NVIC_EnableIRQ(USART1_IRQn);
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
