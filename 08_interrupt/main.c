/**
 ******************************************************************************
 * @file    main.c
 * @brief   08 Interrupt: external interrupt (EXTI0) + NVIC priority management
 *                       外部中断（EXTI0）+ NVIC 优先级管理
 *
 * @target  STM32F103C8T6 (Blue Pill)
 *
 * Wiring / 接线:
 *   Button : PA0 (one side to 3.3V / 一端接 3.3V) -> rising-edge trigger / 上升沿触发
 *   LED    : PC13 (onboard, active LOW / 板载，低电平点亮)
 *   USART1 : PA9/PA10 -> printf output / printf 输出
 *
 * CubeMX  : RCC -> HSE = Crystal; USART1 = Asynchronous;
 *           PA0 = GPIO_EXTI0; NVIC tab -> enable "EXTI line0 interrupt".
 *           RCC -> HSE 选晶振；USART1 异步；PA0 设为 GPIO_EXTI0；
 *           NVIC 页勾选 EXTI line0 中断。
 ******************************************************************************
 */

#include "stm32f1xx_hal.h"
#include <stdio.h>

UART_HandleTypeDef huart1;

#define LED_PIN  GPIO_PIN_13
#define LED_PORT GPIOC
#define BTN_PIN  GPIO_PIN_0
#define BTN_PORT GPIOA

static volatile uint8_t  event_pending = 0; /* set by ISR, cleared by main / 中断置位，主循环清除 */
static volatile uint32_t press_count = 0;
static uint32_t last_press_tick = 0;

void SystemClock_Config(void);
static void MX_GPIO_Init(void);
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
  MX_GPIO_Init();
  MX_USART1_UART_Init();

  printf("\r\n=== 08 EXTI demo / 外部中断示例 ===\r\n");
  printf("Press the button: ISR toggles the LED, main loop prints.\r\n");
  printf("按下按键：中断里翻转 LED，主循环打印消息。\r\n");

  while (1)
  {
    /* The main loop stays responsive — it only reacts to a flag.
       主循环保持响应——它只是检查一个标志位。 */
    if (event_pending)
    {
      event_pending = 0;
      printf("Button pressed (%lu times), LED toggled. / 按键按下（第 %lu 次），LED 已翻转。\r\n",
             press_count);
    }
  }
}

/**
 * @brief  EXTI callback — called from EXTI0_IRQHandler via HAL_GPIO_EXTI_IRQHandler.
 *         EXTI 回调——由 EXTI0_IRQHandler 经 HAL_GPIO_EXTI_IRQHandler 调用。
 * @note   Keep it short: toggle LED, count, set flag. No printf here!
 *         保持简短：翻转 LED、计数、置标志。不要在这里 printf！
 */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
  if (GPIO_Pin == BTN_PIN)
  {
    uint32_t now = HAL_GetTick();
    if (now - last_press_tick > 50) /* 50 ms software debounce / 50ms 软件消抖 */
    {
      last_press_tick = now;
      HAL_GPIO_TogglePin(LED_PORT, LED_PIN);
      press_count++;
      event_pending = 1;
    }
  }
}

static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* Clocks: GPIO + AFIO (AFIO is required for EXTI on STM32F1!)
     时钟：GPIO 与 AFIO（F1 上使用 EXTI 必须开 AFIO 时钟！） */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_AFIO_CLK_ENABLE();

  /* LED: push-pull output, default off / 推挽输出，默认熄灭 */
  HAL_GPIO_WritePin(LED_PORT, LED_PIN, GPIO_PIN_SET);
  GPIO_InitStruct.Pin = LED_PIN;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LED_PORT, &GPIO_InitStruct);

  /* Button: EXTI on rising edge with pull-down / 上升沿触发外部中断，下拉 */
  GPIO_InitStruct.Pin = BTN_PIN;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct.Pull = GPIO_PULLDOWN;
  HAL_GPIO_Init(BTN_PORT, &GPIO_InitStruct);

  /* ---- NVIC configuration / NVIC 配置 ----
     Priority grouping 2: 2 bits preemption priority, 2 bits subpriority.
     优先级分组 2：2 位抢占优先级 + 2 位子优先级。
     A lower number = higher urgency; a higher preemption priority can
     interrupt a lower one. 数值越小优先级越高；抢占优先级高的中断
     可以打断抢占优先级低的中断。 */
  HAL_NVIC_SetPriorityGrouping(NVIC_PRIORITYGROUP_2);
  HAL_NVIC_SetPriority(EXTI0_IRQn, 1, 0); /* preemption=1, sub=0 / 抢占=1，子优先级=0 */
  HAL_NVIC_EnableIRQ(EXTI0_IRQn);
  /* CubeIDE generates EXTI0_IRQHandler (calling HAL_GPIO_EXTI_IRQHandler)
     in stm32f1xx_it.c once EXTI0 is enabled in the .ioc NVIC tab.
     在 .ioc 的 NVIC 页使能 EXTI0 后，CubeIDE 会在 stm32f1xx_it.c 中生成
     调用 HAL_GPIO_EXTI_IRQHandler 的 EXTI0_IRQHandler。 */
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
