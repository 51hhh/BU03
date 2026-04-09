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
#include "bu03_driver.h"
#include "bu03_ranging.h"
#include "bu03_config.h"
#include "dw3000_spi.h"
#include "dw3000_reg.h"
#include <stdio.h>
#include <string.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* ---- Role Selection: from bu03_config.h ---- */
#ifndef BU03_ROLE
#define BU03_ROLE  0
#endif

#define MY_PAN_ID       BU03_PAN_ID
#define TAG_ADDR        BU03_TAG_ADDR
#define ANCHOR_ADDR     BU03_ANCHOR_ADDR
#define RANGING_INTERVAL_MS  BU03_RANGING_INTERVAL_MS
#define ANT_SPACING_M   BU03_ANT_SPACING_M

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
bu03_dev_info_t         bu03_info;
bu03_status_t           bu03_status;
bu03_phy_config_t       bu03_phy_cfg;
bu03_ranging_config_t   bu03_rng_cfg;
bu03_ranging_result_t   bu03_rng_result;

/* UART output buffer */
static char uart_buf[128];

/* Debug variables - visible in CLion debugger Watch window */
volatile uint32_t dbg_dev_id     = 0;     /* DEV_ID read from SPI */
volatile uint32_t dbg_sys_status = 0;     /* SYS_STATUS after reset */
volatile int      dbg_init_step  = 0;     /* tracks init progress: 1=gpio, 2=spi, 3=reset, 4=idle, 5=devid_read, 6=devid_ok, 7=fast_spi */
volatile int      dbg_cfg_step   = 0;     /* tracks configure progress */
volatile int      dbg_error_code = 0;     /* last error code */
/* TWR runtime sampling counters */
volatile uint32_t dbg_twr_ok_count = 0;
volatile uint32_t dbg_twr_fail_count = 0;
volatile int      dbg_last_twr_status = 0;
volatile uint32_t dbg_last_fail_sts = 0;
volatile float    dbg_last_distance = 0.0f;
volatile float    dbg_last_angle = 0.0f;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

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

  /* ---- Debug: announce start via UART ---- */
  {
      const char *msg = "[BU03] Starting init...\r\n";
      HAL_UART_Transmit(&huart1, (uint8_t *)msg, strlen(msg), 50);
  }

  dbg_init_step = 1;  /* about to call bu03_init */

  /* ---- Initialize BU03 UWB module ---- */
  bu03_status = bu03_init(&bu03_info);
  dbg_dev_id     = bu03_info.dev_id;
  dbg_error_code = (int)bu03_status;
  dbg_init_step  = (bu03_status == BU03_OK) ? 10 : -1;  /* 10=success, -1=fail */

  if (bu03_status != BU03_OK) {
      int len = snprintf(uart_buf, sizeof(uart_buf),
                         "[BU03] init FAILED! status=%d, dev_id=0x%08lX\r\n",
                         (int)bu03_status, (unsigned long)bu03_info.dev_id);
      HAL_UART_Transmit(&huart1, (uint8_t *)uart_buf, len, 100);

      /* Also try a raw SPI read of DEV_ID for diagnostics */
      {
          extern SPI_HandleTypeDef hspi2;
          uint8_t raw_hdr = 0x00;  /* 1-byte header: read base=0, sub=0 */
          uint8_t raw_rx[4] = {0};
          HAL_GPIO_WritePin(DW3000_CS_GPIO_Port, DW3000_CS_Pin, GPIO_PIN_RESET);
          HAL_SPI_Transmit(&hspi2, &raw_hdr, 1, 10);
          HAL_SPI_Receive(&hspi2, raw_rx, 4, 10);
          HAL_GPIO_WritePin(DW3000_CS_GPIO_Port, DW3000_CS_Pin, GPIO_PIN_SET);

          len = snprintf(uart_buf, sizeof(uart_buf),
                         "[BU03] RAW SPI DEV_ID bytes: %02X %02X %02X %02X\r\n",
                         raw_rx[0], raw_rx[1], raw_rx[2], raw_rx[3]);
          HAL_UART_Transmit(&huart1, (uint8_t *)uart_buf, len, 100);
      }

      HAL_GPIO_WritePin(LED_R_GPIO_Port, LED_R_Pin, GPIO_PIN_SET);
      /* Halt: blink red LED 200ms = init fail */
      while (1) {
          HAL_GPIO_TogglePin(LED_R_GPIO_Port, LED_R_Pin);
          HAL_Delay(200);
      }
  }

  {
      int len = snprintf(uart_buf, sizeof(uart_buf),
                         "[BU03] init OK! dev_id=0x%08lX (model=%u ver=%u rev=%u)\r\n",
                         (unsigned long)bu03_info.dev_id,
                         bu03_info.model, bu03_info.ver, bu03_info.rev);
      HAL_UART_Transmit(&huart1, (uint8_t *)uart_buf, len, 100);
  }
  HAL_GPIO_WritePin(LED_G_GPIO_Port, LED_G_Pin, GPIO_PIN_SET);

  /* ---- Configure PHY ---- */
  bu03_get_default_config(&bu03_phy_cfg);
  bu03_phy_cfg.channel         = BU03_CHANNEL;
  bu03_phy_cfg.datarate        = BU03_DATARATE;
  bu03_phy_cfg.preamble_len    = BU03_PREAMBLE;
  bu03_phy_cfg.sfd_type        = BU03_SFD;
  bu03_phy_cfg.pac             = BU03_PAC;
  bu03_phy_cfg.tx_preamble_code = BU03_PREAMBLE_CODE;
  bu03_phy_cfg.rx_preamble_code = BU03_PREAMBLE_CODE;
#if (BU03_ROLE == 0)
  bu03_phy_cfg.pdoa_mode = BU03_PDOA_MODE_OFF;
#else
  bu03_phy_cfg.pdoa_mode = BU03_PDOA_MODE_CFG;
#endif

  {
      const char *msg = "[BU03] Configuring PHY...\r\n";
      HAL_UART_Transmit(&huart1, (uint8_t *)msg, strlen(msg), 50);
  }

  dbg_cfg_step = 1;  /* about to configure */

  bu03_status = bu03_configure(&bu03_phy_cfg);
  dbg_error_code = (int)bu03_status;
  dbg_cfg_step   = (bu03_status == BU03_OK) ? 10 : -1;
  if (bu03_status != BU03_OK) {
      int len = snprintf(uart_buf, sizeof(uart_buf),
                         "[BU03] configure FAILED! status=%d\r\n",
                         (int)bu03_status);
      HAL_UART_Transmit(&huart1, (uint8_t *)uart_buf, len, 100);
      HAL_GPIO_WritePin(LED_R_GPIO_Port, LED_R_Pin, GPIO_PIN_SET);
      /* Halt: blink red LED 500ms = config fail, repeat debug print */
      while (1) {
          HAL_GPIO_TogglePin(LED_R_GPIO_Port, LED_R_Pin);
          uint32_t sts = dw3000_spi_read32(DW3000_SYS_STATUS);
          uint32_t sys_state = dw3000_spi_read32(DW3000_SYS_STATE_LO);
          uint16_t pll_cfg = dw3000_spi_read16(DW3000_PLL_CFG);
          uint16_t clk_ctrl = dw3000_spi_read16(DW3000_CLK_CTRL);
          uint8_t  pll_cal = dw3000_spi_read8(DW3000_PLL_CAL);
          int l2 = snprintf(uart_buf, sizeof(uart_buf),
                            "[ERR] cfg=%d STS=0x%08lX ST=0x%08lX PLL=0x%04X CLK=0x%04X CAL=0x%02X\r\n",
                            (int)bu03_status,
                            (unsigned long)sts,
                            (unsigned long)sys_state,
                            pll_cfg, clk_ctrl, pll_cal);
          HAL_UART_Transmit(&huart1, (uint8_t *)uart_buf, l2, 200);
          HAL_Delay(1000);
      }
  }

  {
      const char *msg = "[BU03] Configure OK! Starting ranging...\r\n";
      HAL_UART_Transmit(&huart1, (uint8_t *)msg, strlen(msg), 50);
  }

  /* Configure OK indicator: blue blink 3 times for both TAG and ANCHOR */
  for (int i = 0; i < 6; i++) {
      HAL_GPIO_TogglePin(LED_B_GPIO_Port, LED_B_Pin);
      HAL_Delay(100);
  }
  HAL_GPIO_WritePin(LED_B_GPIO_Port, LED_B_Pin, GPIO_PIN_RESET);

  /* ---- Setup Ranging Config ---- */
#if (BU03_ROLE == 0)
  /* TAG */
  bu03_rng_cfg.my_short_addr = TAG_ADDR;
  bu03_rng_cfg.peer_addr     = ANCHOR_ADDR;
#else
  /* ANCHOR */
  bu03_rng_cfg.my_short_addr = ANCHOR_ADDR;
  bu03_rng_cfg.peer_addr     = TAG_ADDR;
#endif
  bu03_rng_cfg.my_pan_id     = MY_PAN_ID;
  bu03_rng_cfg.pdoa_enabled  = (bu03_phy_cfg.pdoa_mode != BU03_PDOA_MODE_OFF);
  bu03_rng_cfg.ant_spacing_m = ANT_SPACING_M;
  bu03_rng_cfg.channel       = bu03_phy_cfg.channel;

  /* ---- Ready: green solid, waiting for ranging ---- */
  HAL_GPIO_WritePin(LED_G_GPIO_Port, LED_G_Pin, GPIO_PIN_SET);

  uint32_t last_ok_tick = 0;

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */

#if (BU03_ROLE == 0)
    /* ---- TAG: Initiate TWR ---- */
    bu03_status = bu03_tag_do_twr(&bu03_rng_cfg, &bu03_rng_result);
    dbg_last_twr_status = (int)bu03_status;
    if (bu03_status == BU03_OK && bu03_rng_result.valid) {
      dbg_twr_ok_count++;
      dbg_last_distance = bu03_rng_result.distance_m;
      dbg_last_angle = bu03_rng_result.angle_deg;
      last_ok_tick = HAL_GetTick();
        int len = snprintf(uart_buf, sizeof(uart_buf),
                           "D:%.3f m A:%.1f deg\r\n",
                           bu03_rng_result.distance_m,
                           bu03_rng_result.angle_deg);
        HAL_UART_Transmit(&huart1, (uint8_t *)uart_buf, len, 50);
    } else {
      dbg_twr_fail_count++;
    }
    /* LED: blue if connected recently (<1s), else green (waiting) */
    if ((HAL_GetTick() - last_ok_tick) < 1000 && last_ok_tick != 0) {
        HAL_GPIO_WritePin(LED_G_GPIO_Port, LED_G_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(LED_B_GPIO_Port, LED_B_Pin, GPIO_PIN_SET);
    } else {
        HAL_GPIO_WritePin(LED_B_GPIO_Port, LED_B_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(LED_G_GPIO_Port, LED_G_Pin, GPIO_PIN_SET);
    }
    HAL_Delay(RANGING_INTERVAL_MS);

#else
    /* ---- ANCHOR: Wait for Poll, respond ---- */
    bu03_status = bu03_anchor_respond_twr(&bu03_rng_cfg, &bu03_rng_result);
    dbg_last_twr_status = (int)bu03_status;
    if (bu03_status == BU03_OK && bu03_rng_result.valid) {
      dbg_twr_ok_count++;
      last_ok_tick = HAL_GetTick();
        if (bu03_rng_cfg.pdoa_enabled) {
            int len = snprintf(uart_buf, sizeof(uart_buf),
                               "PDOA:%.4f rad  Angle:%.1f deg\r\n",
                               bu03_rng_result.pdoa_rad,
                               bu03_rng_result.angle_deg);
            HAL_UART_Transmit(&huart1, (uint8_t *)uart_buf, len, 50);
        }
    } else {
        dbg_twr_fail_count++;
    }
    /* LED: blue if connected recently (<1s), else green (waiting) */
    if ((HAL_GetTick() - last_ok_tick) < 1000 && last_ok_tick != 0) {
        HAL_GPIO_WritePin(LED_G_GPIO_Port, LED_G_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(LED_B_GPIO_Port, LED_B_Pin, GPIO_PIN_SET);
    } else {
        HAL_GPIO_WritePin(LED_B_GPIO_Port, LED_B_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(LED_G_GPIO_Port, LED_G_Pin, GPIO_PIN_SET);
    }
#endif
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
