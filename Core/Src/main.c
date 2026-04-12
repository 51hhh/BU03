/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "can.h"
#include "dma.h"
#include "spi.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "platform_config.h"
#include "platform_port.h"
#include "dw3000_hw.h"
#include "dw3000_spi.h"
#include "dwhw.h"
#include "dwphy.h"
#include "dwmac.h"
#include "ranging.h"
#include "deca_device_api.h"
#include "log.h"
#include <stdio.h>
#include <string.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
static const char *LOG_TAG = "MAIN";
static char uart_buf[128];

/* 调试变量 — GDB/OpenOCD 可观测 */
volatile int      dbg_init_step      = 0;
volatile uint32_t dbg_dev_id         = 0;
volatile int      dbg_error_code     = 0;
volatile int      dbg_cfg_step       = 0;
volatile uint32_t dbg_twr_ok_count   = 0;
volatile uint32_t dbg_twr_fail_count = 0;
volatile int      dbg_last_twr_status = 0;
volatile float    dbg_last_distance  = 0.0f;
volatile uint32_t dbg_last_tick      = 0;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* ---- libdeca 回调 ---- */

static void on_rx(const struct rxbuf *buf)
{
    twr_handle_message(buf);
}

static void on_timeout(uint32_t status)
{
    dbg_twr_fail_count++;
}

static void on_error(uint32_t status)
{
    dbg_twr_fail_count++;
}

static void on_twr_result(uint64_t src, uint64_t dst, uint16_t dist_cm, uint16_t seq)
{
    if (dist_cm >= 0xFFFE) {  /* TWR_FAILED_VALUE or TWR_OK_VALUE */
        dbg_twr_fail_count++;
        return;
    }
    dbg_twr_ok_count++;
    dbg_last_distance = dist_cm / 100.0f;
    dbg_last_tick = HAL_GetTick();
    int len = snprintf(uart_buf, sizeof(uart_buf),
                       "D:%.3f m seq:%u\r\n", dbg_last_distance, seq);
    HAL_UART_Transmit(&huart1, (uint8_t *)uart_buf, len, 50);
}

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_CAN1_Init();
  MX_USART1_UART_Init();
  MX_USART3_UART_Init();
  MX_CAN2_Init();
  MX_SPI1_Init();
  MX_SPI2_Init();
  MX_TIM10_Init();
  /* USER CODE BEGIN 2 */

  /* ---- Boot indicator: green fast blink ---- */
  for (int i = 0; i < 6; i++) {
      HAL_GPIO_TogglePin(LED_G_GPIO_Port, LED_G_Pin);
      HAL_Delay(50);
  }
  HAL_GPIO_WritePin(LED_G_GPIO_Port, LED_G_Pin, GPIO_PIN_RESET);

  {
      const char *msg = "[BU03] libdeca init...\r\n";
      HAL_UART_Transmit(&huart1, (uint8_t *)msg, strlen(msg), 50);
  }

  /* ---- Step 1: Platform init ---- */
  dbg_init_step = 1;
  deca_usleep_init();
  dw3000_hw_init();

  /* Wake up DW3000 from potential deep sleep */
  dw3000_hw_wakeup();
  HAL_Delay(5);

  /* Hardware reset — DW3000 enters INIT_RC state after RST release */
  dw3000_spi_speed_slow();
  dw3000_hw_reset();

  /* ---- Step 2: Hardware init (SPI probe + DEV_ID read) ---- */
  dbg_init_step = 2;
  {
      int ok = dwhw_init();
      if (!ok) {
          dbg_error_code = -1;
          int len = snprintf(uart_buf, sizeof(uart_buf),
                             "[BU03] dwhw_init FAILED!\r\n");
          HAL_UART_Transmit(&huart1, (uint8_t *)uart_buf, len, 100);
          HAL_GPIO_WritePin(LED_R_GPIO_Port, LED_R_Pin, GPIO_PIN_SET);
          while (1) { HAL_GPIO_TogglePin(LED_R_GPIO_Port, LED_R_Pin); HAL_Delay(200); }
      }
  }
  dbg_dev_id = dwt_readdevid();
  {
      int len = snprintf(uart_buf, sizeof(uart_buf),
                         "[BU03] dwhw_init OK, dev_id=0x%08lX\r\n",
                         (unsigned long)dbg_dev_id);
      HAL_UART_Transmit(&huart1, (uint8_t *)uart_buf, len, 100);
  }
  dbg_init_step = 3;

  /* ---- Step 3: PHY config ---- */
  dbg_cfg_step = 1;
  if (!dwphy_config()) {
      dbg_error_code = -2;
      int len = snprintf(uart_buf, sizeof(uart_buf),
                         "[BU03] dwphy_config FAILED!\r\n");
      HAL_UART_Transmit(&huart1, (uint8_t *)uart_buf, len, 100);
      HAL_GPIO_WritePin(LED_R_GPIO_Port, LED_R_Pin, GPIO_PIN_SET);
      while (1) { HAL_GPIO_TogglePin(LED_R_GPIO_Port, LED_R_Pin); HAL_Delay(500); }
  }
  dbg_cfg_step = 5;

  /* ---- Step 4: MAC init ---- */
#if (UWB_ROLE == 0)
  uint16_t my_addr = UWB_TAG_ADDR;
#else
  uint16_t my_addr = UWB_ANCHOR_ADDR;
#endif

  if (!dwmac_init(UWB_PAN_ID, my_addr, on_rx, on_timeout, on_error)) {
      dbg_error_code = -3;
      int len = snprintf(uart_buf, sizeof(uart_buf),
                         "[BU03] dwmac_init FAILED!\r\n");
      HAL_UART_Transmit(&huart1, (uint8_t *)uart_buf, len, 100);
      HAL_GPIO_WritePin(LED_R_GPIO_Port, LED_R_Pin, GPIO_PIN_SET);
      while (1) { HAL_GPIO_TogglePin(LED_R_GPIO_Port, LED_R_Pin); HAL_Delay(300); }
  }
  dbg_cfg_step = 8;

  /* ---- Step 5: Enable IRQ + antenna delay + TWR ---- */
  dw3000_hw_init_interrupt();
  dwphy_set_antenna_delay(UWB_ANT_DELAY);
  twr_init(UWB_TWR_DELAY_US, true);
  twr_set_observer(on_twr_result);

#if (UWB_ROLE == 1)
  /* ANCHOR: 进入持续 RX 监听模式 */
  dwmac_set_rx_reenable(true);
#endif

  dbg_cfg_step = 10;

  {
      const char *msg = "[BU03] Init complete, starting ranging\r\n";
      HAL_UART_Transmit(&huart1, (uint8_t *)msg, strlen(msg), 50);
  }

  /* Config OK: blue blink 3 times */
  for (int i = 0; i < 6; i++) {
      HAL_GPIO_TogglePin(LED_B_GPIO_Port, LED_B_Pin);
      HAL_Delay(100);
  }
  HAL_GPIO_WritePin(LED_B_GPIO_Port, LED_B_Pin, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(LED_G_GPIO_Port, LED_G_Pin, GPIO_PIN_SET);

  uint32_t last_twr_tick = 0;

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */

    /* 处理 DW3000 中断 (SPI polling mode) */
    dw3000_hw_process_irq();

    /* 处理 IRQ 产生的事件 (bare-metal polling) */
    dwtask_process();

#if (UWB_ROLE == 0)
    /* ---- TAG: 定时发起 DS-TWR ---- */
    if ((HAL_GetTick() - last_twr_tick) >= UWB_RANGING_INTERVAL_MS) {
        last_twr_tick = HAL_GetTick();
        if (!twr_start((uint64_t)UWB_ANCHOR_ADDR)) {
            dbg_twr_fail_count++;
        }
    }
#endif
    /* ANCHOR: 被动接收, 由 on_rx 回调自动处理 */

    /* LED 状态: 蓝色=最近有测距成功, 绿色=等待中 */
    if (dbg_last_tick != 0 && (HAL_GetTick() - dbg_last_tick) < 1000) {
        HAL_GPIO_WritePin(LED_G_GPIO_Port, LED_G_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(LED_B_GPIO_Port, LED_B_Pin, GPIO_PIN_SET);
    } else {
        HAL_GPIO_WritePin(LED_B_GPIO_Port, LED_B_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(LED_G_GPIO_Port, LED_G_Pin, GPIO_PIN_SET);
    }
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

    // 这是使用openocd调试关键，如果不设置会导致调试跑分，每次重新生成项目会丢失。
    // 先将时钟源选择为内部时钟
    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_SYSCLK;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
    {
        Error_Handler();
    }


  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 6;
  RCC_OscInitStruct.PLL.PLLN = 168;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
