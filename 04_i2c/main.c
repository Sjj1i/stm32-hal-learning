/**
 ******************************************************************************
 * @file    main.c
 * @brief   04 I2C: read/write AT24C02 EEPROM (HAL_I2C_Mem_Read/Write)
 *                  读写 AT24C02 EEPROM
 *
 * @target  STM32F103C8T6 (Blue Pill)
 *
 * Wiring / 接线 (AT24C02 module / 模块):
 *   PB6 -> SCL (I2C1)
 *   PB7 -> SDA (I2C1)
 *   3.3V, GND; module usually has 10k pull-ups on board / 模块一般自带上拉电阻
 *   A0/A1/A2 -> GND => 7-bit address 0x50 / 器件 7 位地址为 0x50
 *
 * CubeMX  : RCC -> HSE = Crystal; USART1 = Asynchronous (for printf);
 *           I2C1 = I2C mode. No NVIC needed (blocking mode / 阻塞模式).
 ******************************************************************************
 */

#include "stm32f1xx_hal.h"
#include <stdio.h>
#include <string.h>

I2C_HandleTypeDef hi2c1;
UART_HandleTypeDef huart1;

/* AT24C02: 7-bit address 0x50; HAL wants the 8-bit (shifted) address.
   AT24C02：7 位地址 0x50；HAL 需要左移一位后的 8 位地址。 */
#define EEPROM_ADDR   (0x50 << 1)   /* 0xA0 */
#define EEPROM_MEM_ADDR 0x10        /* byte address we play with / 实验用的存储单元地址 */

void SystemClock_Config(void);
static void MX_I2C1_Init(void);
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
  MX_I2C1_Init();

  printf("\r\n=== 04 I2C EEPROM demo / I2C EEPROM 示例 ===\r\n");

  /* 1. Is the chip on the bus? / 检测设备是否在线 */
  if (HAL_I2C_IsDeviceReady(&hi2c1, EEPROM_ADDR, 3, 100) == HAL_OK)
  {
    printf("AT24C02 found at 0x%02X / 检测到 AT24C02，地址 0x%02X\r\n", EEPROM_ADDR, EEPROM_ADDR);
  }
  else
  {
    printf("AT24C02 NOT found, check wiring! / 未检测到 AT24C02，请检查接线！\r\n");
    Error_Handler();
  }

  /* 2. Write one byte, wait for the internal write cycle, read it back.
     写入一个字节，等待内部写周期完成，再读回。 */
  uint8_t tx = 0x5A, rx = 0x00;

  if (HAL_I2C_Mem_Write(&hi2c1, EEPROM_ADDR, EEPROM_MEM_ADDR,
                        I2C_MEMADD_SIZE_8BIT, &tx, 1, 100) != HAL_OK)
  {
    printf("Write failed / 写入失败\r\n");
    Error_Handler();
  }
  HAL_Delay(5); /* AT24C02 write cycle time tWR <= 5 ms / 写周期最长 5ms */

  if (HAL_I2C_Mem_Read(&hi2c1, EEPROM_ADDR, EEPROM_MEM_ADDR,
                       I2C_MEMADD_SIZE_8BIT, &rx, 1, 100) != HAL_OK)
  {
    printf("Read failed / 读取失败\r\n");
    Error_Handler();
  }

  printf("Wrote 0x%02X @ 0x%02X, read back 0x%02X -> %s\r\n",
         tx, EEPROM_MEM_ADDR, rx, (tx == rx) ? "OK / 成功" : "FAIL / 失败");

  /* 3. Multi-byte: write a string, read it back / 多字节：写入字符串并读回 */
  const char msg[] = "STM32-I2C";
  char buf[sizeof(msg)] = {0};

  HAL_I2C_Mem_Write(&hi2c1, EEPROM_ADDR, 0x20,
                    I2C_MEMADD_SIZE_8BIT, (uint8_t *)msg, sizeof(msg), 100);
  HAL_Delay(5);
  HAL_I2C_Mem_Read(&hi2c1, EEPROM_ADDR, 0x20,
                   I2C_MEMADD_SIZE_8BIT, (uint8_t *)buf, sizeof(buf), 100);

  printf("String written  : %s\r\n", msg);
  printf("String read back: %s\r\n", buf);
  printf("Verify: %s\r\n", (strcmp(msg, buf) == 0) ? "OK / 成功" : "FAIL / 失败");

  while (1)
  {
    HAL_Delay(1000); /* done / 实验完成，空转 */
  }
}

static void MX_I2C1_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* Clocks / 时钟 */
  __HAL_RCC_I2C1_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /* PB6 SCL, PB7 SDA: alternate-function OPEN-DRAIN (I2C needs it!)
     PB6/PB7：复用开漏输出（I2C 总线要求开漏 + 上拉） */
  GPIO_InitStruct.Pin = GPIO_PIN_6 | GPIO_PIN_7;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_OD;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* I2C1: standard mode 100 kHz, 7-bit addressing / 标准模式 100kHz，7 位地址 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.ClockSpeed = 100000;
  hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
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
