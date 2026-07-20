/**
 ******************************************************************************
 * @file    main.c
 * @brief   07 DMA: memory-to-memory copy + UART TX via DMA
 *                  内存到内存搬运 + 串口 DMA 发送
 *
 * @target  STM32F103C8T6 (Blue Pill)
 *
 * Wiring / 接线: USART1 PA9/PA10 -> USB-TTL for output / 接 USB 转串口观察输出
 *
 * CubeMX  : RCC -> HSE = Crystal; USART1 = Asynchronous;
 *           DMA settings tab -> ADD: USART1_TX (DMA1 Channel4);
 *           NVIC tab -> enable "DMA1 channel4 global interrupt".
 *           RCC -> HSE 选晶振；USART1 异步；
 *           DMA 页添加 USART1_TX（DMA1 通道 4）；
 *           NVIC 页勾选 DMA1 通道 4 全局中断。
 ******************************************************************************
 */

#include "stm32f1xx_hal.h"
#include <stdio.h>
#include <string.h>

UART_HandleTypeDef huart1;
DMA_HandleTypeDef hdma_m2m;        /* memory-to-memory channel / 内存搬运通道 */
DMA_HandleTypeDef hdma_usart1_tx;  /* USART1_TX = DMA1 Channel4 on F1 / F1 上为 DMA1 通道4 */

static volatile uint8_t tx_done;   /* set by TxCpltCallback / 发送完成标志 */

void SystemClock_Config(void);
static void MX_USART1_UART_Init(void);
static void MX_DMA_Init(void);

int _write(int fd, char *ptr, int len) /* printf retarget (blocking, CPU-driven) / printf 重定向（阻塞式） */
{
  (void)fd;
  HAL_UART_Transmit(&huart1, (uint8_t *)ptr, (uint16_t)len, HAL_MAX_DELAY);
  return len;
}

int main(void)
{
  HAL_Init();
  SystemClock_Config();
  MX_DMA_Init();            /* DMA channels BEFORE UART uses them / 先初始化 DMA */
  MX_USART1_UART_Init();

  printf("\r\n=== 07 DMA demo / DMA 示例 ===\r\n");

  /* ---- Part 1: memory-to-memory, CPU free / 第一部分：内存搬运，不占用 CPU ---- */
  char src[] = "DMA copied this string without CPU involvement!";
  char dst[sizeof(src)] = {0};

  /* Start the transfer and poll the DMA hardware flags / 启动传输并轮询 DMA 硬件标志 */
  if (HAL_DMA_Start(&hdma_m2m, (uint32_t)src, (uint32_t)dst, sizeof(src)) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_DMA_PollForTransfer(&hdma_m2m, HAL_DMA_FULL_TRANSFER, 100) != HAL_OK)
  {
    Error_Handler();
  }

  printf("M2M src: %s\r\n", src);
  printf("M2M dst: %s\r\n", dst);
  printf("M2M verify: %s\r\n",
         (memcmp(src, dst, sizeof(src)) == 0) ? "OK / 成功" : "FAIL / 失败");

  /* ---- Part 2: UART TX via DMA, CPU can do other work / 第二部分：DMA 发串口，CPU 去干别的 ---- */
  while (1)
  {
    static const char msg[] = "This line was sent by DMA while the CPU counted numbers.\r\n";
    tx_done = 0;
    if (HAL_UART_Transmit_DMA(&huart1, (uint8_t *)msg, sizeof(msg) - 1) != HAL_OK)
    {
      Error_Handler();
    }

    /* While DMA pushes bytes out, the CPU is free — prove it by counting.
       DMA 发送期间 CPU 是空闲的——用计数来证明。 */
    uint32_t cpu_counter = 0;
    while (!tx_done)
    {
      cpu_counter++;
    }
    printf("DMA TX done; CPU counted to %lu meanwhile.\r\n", cpu_counter);
    HAL_Delay(1000);
  }
}

/* UART TX complete callback (fired from DMA1_Channel4_IRQHandler via HAL)
   发送完成回调（由 DMA1_Channel4_IRQHandler 经 HAL 触发） */
void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
  if (huart->Instance == USART1)
  {
    tx_done = 1;
  }
}

static void MX_DMA_Init(void)
{
  /* DMA controller clock / DMA 控制器时钟 */
  __HAL_RCC_DMA1_CLK_ENABLE();

  /* Channel 1: memory-to-memory / 通道 1：内存到内存 */
  hdma_m2m.Instance = DMA1_Channel1;
  hdma_m2m.Init.Direction = DMA_MEMORY_TO_MEMORY;
  hdma_m2m.Init.PeriphInc = DMA_PINC_ENABLE;  /* "peripheral" side = source buffer / 外设侧当源地址用 */
  hdma_m2m.Init.MemInc = DMA_MINC_ENABLE;
  hdma_m2m.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
  hdma_m2m.Init.MemDataAlignment = DMA_MDATAALIGN_BYTE;
  hdma_m2m.Init.Mode = DMA_NORMAL;
  hdma_m2m.Init.Priority = DMA_PRIORITY_LOW;
  if (HAL_DMA_Init(&hdma_m2m) != HAL_OK)
  {
    Error_Handler();
  }

  /* Channel 4: memory -> USART1 TX / 通道 4：内存到 USART1 发送寄存器 */
  hdma_usart1_tx.Instance = DMA1_Channel4;
  hdma_usart1_tx.Init.Direction = DMA_MEMORY_TO_PERIPH;
  hdma_usart1_tx.Init.PeriphInc = DMA_PINC_DISABLE; /* peripheral address fixed / 外设地址固定 */
  hdma_usart1_tx.Init.MemInc = DMA_MINC_ENABLE;     /* memory address steps / 内存地址递增 */
  hdma_usart1_tx.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
  hdma_usart1_tx.Init.MemDataAlignment = DMA_MDATAALIGN_BYTE;
  hdma_usart1_tx.Init.Mode = DMA_NORMAL;
  hdma_usart1_tx.Init.Priority = DMA_PRIORITY_HIGH;
  if (HAL_DMA_Init(&hdma_usart1_tx) != HAL_OK)
  {
    Error_Handler();
  }

  /* Link the DMA handle into the UART handle / 把 DMA 句柄挂到串口句柄上 */
  __HAL_LINKDMA(&huart1, hdmatx, hdma_usart1_tx);

  /* NVIC for DMA1 Channel4 — the .ioc must also enable it so CubeIDE
     generates DMA1_Channel4_IRQHandler calling HAL_DMA_IRQHandler(&hdma_usart1_tx).
     还需在 .ioc 中使能该中断，CubeIDE 才会生成调用
     HAL_DMA_IRQHandler(&hdma_usart1_tx) 的 DMA1_Channel4_IRQHandler。 */
  HAL_NVIC_SetPriority(DMA1_Channel4_IRQn, 1, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel4_IRQn);
}

static void MX_USART1_UART_Init(void)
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
