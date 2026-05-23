/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Register-based RTOS Blink + UART Learning
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "stm32f4xx.h"
#include "cmsis_os.h"

/* Private variables ---------------------------------------------------------*/
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
void GPIO_Init(void);
void UART_Init(void);
void UART_SendChar(char c);
void UART_SendString(const char *str);
void StartDefaultTask(void *argument);

/* Main entry point */
int main(void)
{
  SystemClock_Config();
  GPIO_Init();
  UART_Init();

  osKernelInitialize();
  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);
  osKernelStart();

  while (1)
  {
  }
}

/**
  * @brief System Clock Configuration (Register-based)
  * @retval None
  */
void SystemClock_Config(void)
{
  /* Enable PWR clock */
  RCC->APB1ENR |= RCC_APB1ENR_PWREN;

  /* Set voltage scaling to scale 3 */
  PWR->CR |= PWR_CR_VOS;

  /* Enable HSI oscillator */
  RCC->CR |= RCC_CR_HSION;
  while (!(RCC->CR & RCC_CR_HSIRDY));

  /* Configure PLL: HSI source, M=16, N=336, P=4, Q=2 */
  RCC->PLLCFGR = (RCC_PLLCFGR_PLLSRC_HSI |
                  (16 << RCC_PLLCFGR_PLLM_Pos) |    /* M = 16 */
                  (336 << RCC_PLLCFGR_PLLN_Pos) |   /* N = 336 */
                  (1 << RCC_PLLCFGR_PLLP_Pos) |     /* P = 4 (divide by 4) */
                  (2 << RCC_PLLCFGR_PLLQ_Pos));     /* Q = 2 */

  /* Enable PLL */
  RCC->CR |= RCC_CR_PLLON;
  while (!(RCC->CR & RCC_CR_PLLRDY));

  /* Set flash latency */
  FLASH->ACR |= FLASH_ACR_LATENCY_2WS;

  /* Configure AHB, APB1, APB2 prescalers */
  RCC->CFGR |= (RCC_CFGR_HPRE_DIV1 |      /* AHB = SYSCLK / 1 */
                RCC_CFGR_PPRE1_DIV2 |     /* APB1 = SYSCLK / 2 */
                RCC_CFGR_PPRE2_DIV1);     /* APB2 = SYSCLK / 1 */

  /* Select PLL as system clock source */
  RCC->CFGR |= RCC_CFGR_SW_PLL;
  while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL);

  /* Update SystemCoreClock */
  SystemCoreClock = 84000000;
}

/**
  * @brief GPIO Initialization (Register-based)
  * @retval None
  */
void GPIO_Init(void)
{
  /* Enable GPIOA clock */
  RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;

  /* Configure PA5 (LED) as output push-pull */
  GPIOA->MODER &= ~(GPIO_MODER_MODER5);
  GPIOA->MODER |= (0x1 << GPIO_MODER_MODER5_Pos);  /* Mode = Output */
  GPIOA->OTYPER &= ~(GPIO_OTYPER_OT5);             /* Push-pull */
  GPIOA->OSPEEDR &= ~(GPIO_OSPEEDER_OSPEEDR5);     /* Low speed */
  GPIOA->PUPDR &= ~(GPIO_PUPDR_PUPDR5);            /* No pull */

  /* Initial state: LED off */
  GPIOA->BSRR = (1U << 21);  /* Reset PA5 */

  /* Configure PA2 (USART2_TX) and PA3 (USART2_RX) as alternate function */
  /* PA2 and PA3 */
  GPIOA->MODER &= ~(GPIO_MODER_MODER2 | GPIO_MODER_MODER3);
  GPIOA->MODER |= ((0x2 << GPIO_MODER_MODER2_Pos) |
                   (0x2 << GPIO_MODER_MODER3_Pos));  /* Alternate function */

  /* Set alternate function for PA2, PA3 to AF7 (USART2) */
  GPIOA->AFR[0] &= ~(GPIO_AFRL_AFSEL2 | GPIO_AFRL_AFSEL3);
  GPIOA->AFR[0] |= ((7 << GPIO_AFRL_AFSEL2_Pos) |
                    (7 << GPIO_AFRL_AFSEL3_Pos));

  /* No pull-up/pull-down for UART pins */
  GPIOA->PUPDR &= ~(GPIO_PUPDR_PUPDR2 | GPIO_PUPDR_PUPDR3);
}

/**
  * @brief UART2 Initialization (Register-based, 115200 baud)
  * @retval None
  */
void UART_Init(void)
{
  /* Enable USART2 clock */
  RCC->APB1ENR |= RCC_APB1ENR_USART2EN;

  /* Baud rate calculation: APB1 = 42 MHz, Baud = 115200 */
  /* BRR = APB1 / (16 * Baud) = 42000000 / (16 * 115200) = 22.786... */
  /* Integer = 22, Fraction = 0.786 * 16 = 12.6 -> 13 */
  USART2->BRR = (22 << USART_BRR_DIV_Mantissa_Pos) |
                (13 << USART_BRR_DIV_Fraction_Pos);

  /* Enable USART2: TE=1 (transmitter enable), RE=1 (receiver enable), UE=1 */
  USART2->CR1 |= (USART_CR1_TE | USART_CR1_RE | USART_CR1_UE);
}

/**
  * @brief Send single character via UART
  * @param c Character to send
  * @retval None
  */
void UART_SendChar(char c)
{
  /* Wait until transmit data register is empty */
  while (!(USART2->SR & USART_SR_TXE));

  /* Send character */
  USART2->DR = (uint16_t)c;
}

/**
  * @brief Send string via UART
  * @param str Pointer to string
  * @retval None
  */
void UART_SendString(const char *str)
{
  while (*str)
  {
    UART_SendChar(*str);
    str++;
  }
}

/**
  * @brief LED Toggle (Register-based)
  * @retval None
  */
void LED_Toggle(void)
{
  GPIOA->ODR ^= (1U << 5);  /* XOR PA5 to toggle */
}

/**
  * @brief Default task - Blink LED + Send UART message
  * @param  argument: Not used
  * @retval None
  */
void StartDefaultTask(void *argument)
{
  for(;;)
  {
    LED_Toggle();
    UART_SendString("Hi it's me RTOS\r\n");
    osDelay(pdMS_TO_TICKS(1000));  /* 1 second delay */
  }
}

/**
  * @brief Error Handler
  * @retval None
  */
void Error_Handler(void)
{
  while (1)
  {
  }
}

#ifdef USE_FULL_ASSERT
void assert_failed(uint8_t *file, uint32_t line)
{
}
#endif /* USE_FULL_ASSERT */
