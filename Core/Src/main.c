/**
  ******************************************************************************
  * @file    main.c
  * @brief   Pure FreeRTOS - No CMSIS wrapper
  *          Register-based GPIO + UART
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "stm32f4xx.h"
#include "FreeRTOS.h"       // FreeRTOS core
#include "task.h"           // xTaskCreate, vTaskDelay etc.

/* Task handle ---------------------------------------------------------------*/
TaskHandle_t xBlinkUartTask = NULL;

/* Function prototypes -------------------------------------------------------*/
void SystemClock_Config(void);
void GPIO_Init(void);
void UART_Init(void);
void UART_SendChar(char c);
void UART_SendString(const char *str);
void LED_Toggle(void);
void vBlinkUartTask(void *pvParameters);  // task function

/* Main ----------------------------------------------------------------------*/
int main(void)
{
  SystemClock_Config();
  GPIO_Init();
  UART_Init();

  /* Create task -----------------------------------------------------------*/
  xTaskCreate(
    vBlinkUartTask,       // function that runs as task
    "BlinkUART",          // name (debug only)
    128,                  // stack depth in WORDS (128 words = 512 bytes)
    NULL,                 // parameter passed to task (none)
    1,                    // priority (1 = low, higher number = higher priority)
    &xBlinkUartTask       // handle (optional, NULL if you don't need it)
  );

  /* Start scheduler -------------------------------------------------------*/
  vTaskStartScheduler();  // never returns

  /* Should never reach here */
  while (1) {}
}

/* Task ----------------------------------------------------------------------*/
void vBlinkUartTask(void *pvParameters)
{
  for(;;)
  {
    LED_Toggle();
    UART_SendString("Hi it's me RTOS\r\n");
    vTaskDelay(pdMS_TO_TICKS(1000));  // block task for 1000ms
  }
}

/* System Clock --------------------------------------------------------------*/
void SystemClock_Config(void)
{
  RCC->APB1ENR |= RCC_APB1ENR_PWREN;
  PWR->CR      |= PWR_CR_VOS;

  RCC->CR |= RCC_CR_HSION;
  while (!(RCC->CR & RCC_CR_HSIRDY));

  RCC->PLLCFGR = (RCC_PLLCFGR_PLLSRC_HSI  |
                  (16  << RCC_PLLCFGR_PLLM_Pos) |
                  (336 << RCC_PLLCFGR_PLLN_Pos) |
                  (1   << RCC_PLLCFGR_PLLP_Pos) |
                  (2   << RCC_PLLCFGR_PLLQ_Pos));

  RCC->CR |= RCC_CR_PLLON;
  while (!(RCC->CR & RCC_CR_PLLRDY));

  FLASH->ACR |= FLASH_ACR_LATENCY_2WS;

  RCC->CFGR |= (RCC_CFGR_HPRE_DIV1  |
                RCC_CFGR_PPRE1_DIV2  |
                RCC_CFGR_PPRE2_DIV1);

  RCC->CFGR |= RCC_CFGR_SW_PLL;
  while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL);

  SystemCoreClock = 84000000;
}

/* GPIO Init -----------------------------------------------------------------*/
void GPIO_Init(void)
{
  RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;

  /* PA5 - LED output */
  GPIOA->MODER  &= ~(GPIO_MODER_MODER5);
  GPIOA->MODER  |=  (0x1 << GPIO_MODER_MODER5_Pos);
  GPIOA->OTYPER &= ~(GPIO_OTYPER_OT5);
  GPIOA->PUPDR  &= ~(GPIO_PUPDR_PUPDR5);
  GPIOA->BSRR    =  (1U << 21);

  /* PA2 - USART2_TX, PA3 - USART2_RX alternate function */
  GPIOA->MODER  &= ~(GPIO_MODER_MODER2 | GPIO_MODER_MODER3);
  GPIOA->MODER  |=  ((0x2 << GPIO_MODER_MODER2_Pos) |
                     (0x2 << GPIO_MODER_MODER3_Pos));
  GPIOA->AFR[0] &= ~(GPIO_AFRL_AFSEL2 | GPIO_AFRL_AFSEL3);
  GPIOA->AFR[0] |=  ((7 << GPIO_AFRL_AFSEL2_Pos) |
                     (7 << GPIO_AFRL_AFSEL3_Pos));
  GPIOA->PUPDR  &= ~(GPIO_PUPDR_PUPDR2 | GPIO_PUPDR_PUPDR3);
}

/* UART Init -----------------------------------------------------------------*/
void UART_Init(void)
{
  RCC->APB1ENR |= RCC_APB1ENR_USART2EN;

  /* Baud rate: APB1=42MHz, target=115200 */
  USART2->BRR = (22 << USART_BRR_DIV_Mantissa_Pos) |
                (13 << USART_BRR_DIV_Fraction_Pos);

  USART2->CR1 |= (USART_CR1_TE | USART_CR1_RE | USART_CR1_UE);
}

/* UART Send -----------------------------------------------------------------*/
void UART_SendChar(char c)
{
  while (!(USART2->SR & USART_SR_TXE));
  USART2->DR = (uint16_t)c;
}

void UART_SendString(const char *str)
{
  while (*str) { UART_SendChar(*str++); }
}

/* LED Toggle ----------------------------------------------------------------*/
void LED_Toggle(void)
{
  GPIOA->ODR ^= (1U << 5);
}

/* FreeRTOS required hooks ---------------------------------------------------*/

/* Called if stack overflows - do not return */
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
  (void)xTask;
  (void)pcTaskName;
  while(1) {}
}

/* Called every tick - keep it fast, no blocking calls */
void vApplicationTickHook(void) {}

/* Called when idle - CPU has nothing to do */
void vApplicationIdleHook(void) {}

/* Error handler -------------------------------------------------------------*/
void Error_Handler(void)
{
  while (1) {}
}
