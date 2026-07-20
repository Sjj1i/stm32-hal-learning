/**
 ******************************************************************************
 * @file    main.c
 * @brief   03 SPI: read/write W25Qxx SPI flash (JEDEC ID, erase, program, read)
 *                  读写 W25Qxx SPI Flash（读 JEDEC ID、擦除、写入、读回）
 *
 * @target  STM32F103C8T6 (Blue Pill)
 *
 * Wiring / 接线 (W25Q32/W25Q64 etc.):
 *   PA4 -> CS   (chip select, software controlled / 片选，软件控制)
 *   PA5 -> CLK  (SCK)
 *   PA6 -> DO   (MISO)
 *   PA7 -> DI   (MOSI)
 *   3.3V, GND; WP and HOLD pins -> 3.3V / WP、HOLD 脚接 3.3V
 *
 * CubeMX  : RCC -> HSE = Crystal; USART1 = Asynchronous (for printf);
 *           SPI1 = Full-Duplex Master. No NVIC needed (blocking mode).
 *           RCC -> HSE 选晶振；USART1 异步模式（用于 printf）；
 *           SPI1 全双工主机。使用阻塞模式，无需开中断。
 ******************************************************************************
 */

#include "stm32f1xx_hal.h"
#include <stdio.h>
#include <string.h>

SPI_HandleTypeDef hspi1;
UART_HandleTypeDef huart1;

#define W25_CS_PIN   GPIO_PIN_4
#define W25_CS_PORT  GPIOA

/* W25Qxx instruction set / W25Qxx 指令集 */
#define W25_CMD_JEDEC_ID     0x9F  /* Read JEDEC ID / 读芯片 ID */
#define W25_CMD_WRITE_EN     0x06  /* Write enable / 写使能 */
#define W25_CMD_SECTOR_ERASE 0x20  /* Erase 4 KB sector / 擦除 4KB 扇区 */
#define W25_CMD_PAGE_PROGRAM 0x02  /* Program up to 256 B / 页编程，最多 256 字节 */
#define W25_CMD_READ_DATA    0x03  /* Read data / 读数据 */
#define W25_CMD_READ_SR1     0x05  /* Read status register 1 / 读状态寄存器 1 */
#define W25_SR1_BUSY         0x01  /* Busy bit / 忙标志位 */

void SystemClock_Config(void);
static void MX_SPI1_Init(void);
static void MX_USART1_UART_Init(void);

int _write(int fd, char *ptr, int len) /* printf retarget / printf 重定向 */
{
  (void)fd;
  HAL_UART_Transmit(&huart1, (uint8_t *)ptr, (uint16_t)len, HAL_MAX_DELAY);
  return len;
}

/* ---- Small W25Qxx driver / 简易 W25Qxx 驱动 ---- */

static void W25_Select(void)   { HAL_GPIO_WritePin(W25_CS_PORT, W25_CS_PIN, GPIO_PIN_RESET); } /* CS low  = selected / 拉低选中 */
static void W25_Deselect(void) { HAL_GPIO_WritePin(W25_CS_PORT, W25_CS_PIN, GPIO_PIN_SET);   } /* CS high = release  / 拉高释放 */

static void W25_WriteEnable(void)
{
  uint8_t cmd = W25_CMD_WRITE_EN;
  W25_Select();
  HAL_SPI_Transmit(&hspi1, &cmd, 1, 100);
  W25_Deselect();
}

static void W25_WaitBusy(void) /* Poll status register until BUSY=0 / 轮询状态寄存器直到不忙 */
{
  uint8_t cmd = W25_CMD_READ_SR1, sr;
  W25_Select();
  HAL_SPI_Transmit(&hspi1, &cmd, 1, 100);
  do
  {
    HAL_SPI_Receive(&hspi1, &sr, 1, 100);
  } while (sr & W25_SR1_BUSY);
  W25_Deselect();
}

static void W25_ReadJedecID(uint8_t id[3])
{
  uint8_t cmd = W25_CMD_JEDEC_ID;
  W25_Select();
  HAL_SPI_Transmit(&hspi1, &cmd, 1, 100);
  HAL_SPI_Receive(&hspi1, id, 3, 100); /* [0]=manufacturer [1]=type [2]=capacity / 厂商/类型/容量 */
  W25_Deselect();
}

static void W25_SectorErase(uint32_t addr)
{
  uint8_t buf[4] = {W25_CMD_SECTOR_ERASE,
                    (uint8_t)(addr >> 16), (uint8_t)(addr >> 8), (uint8_t)addr};
  W25_WriteEnable();
  W25_Select();
  HAL_SPI_Transmit(&hspi1, buf, 4, 100);
  W25_Deselect();
  W25_WaitBusy(); /* erase takes tens of ms / 擦除需要几十毫秒 */
}

static void W25_PageProgram(uint32_t addr, const uint8_t *data, uint16_t len) /* len <= 256 */
{
  uint8_t hdr[4] = {W25_CMD_PAGE_PROGRAM,
                    (uint8_t)(addr >> 16), (uint8_t)(addr >> 8), (uint8_t)addr};
  W25_WriteEnable();
  W25_Select();
  HAL_SPI_Transmit(&hspi1, hdr, 4, 100);
  HAL_SPI_Transmit(&hspi1, (uint8_t *)data, len, 100);
  W25_Deselect();
  W25_WaitBusy();
}

static void W25_ReadData(uint32_t addr, uint8_t *data, uint16_t len)
{
  uint8_t hdr[4] = {W25_CMD_READ_DATA,
                    (uint8_t)(addr >> 16), (uint8_t)(addr >> 8), (uint8_t)addr};
  W25_Select();
  HAL_SPI_Transmit(&hspi1, hdr, 4, 100);
  HAL_SPI_Receive(&hspi1, data, len, 100);
  W25_Deselect();
}

int main(void)
{
  HAL_Init();
  SystemClock_Config();
  MX_USART1_UART_Init();
  MX_SPI1_Init();

  printf("\r\n=== 03 SPI flash demo / SPI Flash 示例 ===\r\n");

  /* 1. Read JEDEC ID — check wiring first! / 读 JEDEC ID —— 先验证接线 */
  uint8_t id[3] = {0};
  W25_ReadJedecID(id);
  printf("JEDEC ID: %02X %02X %02X", id[0], id[1], id[2]);
  if (id[0] == 0xEF)
  {
    printf("  (Winbond detected / 检测到华邦芯片)\r\n");
  }
  else
  {
    printf("  (unexpected, check wiring! / 异常，请检查接线！)\r\n");
  }

  /* 2. Erase sector 0, program 16 bytes, read back and verify
     擦除 0 号扇区，写入 16 字节，读回校验 */
  const char msg[] = "Hello SPI Flash!";
  uint8_t readback[sizeof(msg)] = {0};

  W25_SectorErase(0x000000);
  W25_PageProgram(0x000000, (const uint8_t *)msg, sizeof(msg));
  W25_ReadData(0x000000, readback, sizeof(readback));

  printf("Written  : %s\r\n", msg);
  printf("Read back: %s\r\n", readback);
  printf("Verify   : %s\r\n",
         (memcmp(msg, readback, sizeof(msg)) == 0) ? "OK / 成功" : "FAIL / 失败");

  while (1)
  {
    HAL_Delay(1000); /* nothing more to do / 实验完成，空转 */
  }
}

static void MX_SPI1_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* Clocks / 时钟 */
  __HAL_RCC_SPI1_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();

  /* PA5 SCK, PA7 MOSI: alternate-function push-pull / 复用推挽 */
  GPIO_InitStruct.Pin = GPIO_PIN_5 | GPIO_PIN_7;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /* PA6 MISO: input / 输入 */
  GPIO_InitStruct.Pin = GPIO_PIN_6;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /* PA4 CS: plain GPIO output, default HIGH (deselected) / 普通输出，默认拉高 */
  W25_Deselect();
  GPIO_InitStruct.Pin = W25_CS_PIN;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(W25_CS_PORT, &GPIO_InitStruct);

  /* SPI1: mode 0 (CPOL=0, CPHA=0), 8-bit, MSB first, 72/8 = 9 MHz
     SPI1：模式 0，8 位，高位先行，9MHz */
  hspi1.Instance = SPI1;
  hspi1.Init.Mode = SPI_MODE_MASTER;
  hspi1.Init.Direction = SPI_DIRECTION_2LINES;
  hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi1.Init.NSS = SPI_NSS_SOFT;            /* CS handled by software / 软件控制片选 */
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_8;
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi1.Init.CRCPolynomial = 10;
  if (HAL_SPI_Init(&hspi1) != HAL_OK)
  {
    Error_Handler();
  }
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
