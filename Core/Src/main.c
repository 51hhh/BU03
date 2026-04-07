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
#include <stdio.h>
#include <string.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* ---- Role Selection: Set by compile flag or DIP switch ---- */
/* 0 = TAG (initiator), 1 = ANCHOR (responder) */
#ifndef BU03_ROLE
#define BU03_ROLE  0
#endif

/* Node addressing */
#define MY_PAN_ID       0xDECA
#define TAG_ADDR        0x0001
#define ANCHOR_ADDR     0x0002

/* Ranging interval for TAG (ms) */
#define RANGING_INTERVAL_MS  100

/* PDOA antenna spacing in meters (between BU03 dual antennas, typical ~20mm) */
#define ANT_SPACING_M   0.020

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
/* Hardware-level diagnostic variables */
volatile uint32_t dbg_spi2_cr1   = 0;     /* SPI2->CR1 register */
volatile uint32_t dbg_spi2_sr    = 0;     /* SPI2->SR register */
volatile uint32_t dbg_gpioi_idr  = 0;     /* GPIOI input data register */
volatile uint32_t dbg_gpioi_moder = 0;    /* GPIOI mode register */
volatile uint32_t dbg_gpioi_afrl = 0;     /* GPIOI AF low register */
volatile uint32_t dbg_gpioi_afrh = 0;     /* GPIOI AF high register */
volatile uint32_t dbg_raw_spi_rx = 0;     /* raw 4-byte SPI read result */
volatile uint32_t dbg_spi_hal_ret = 0;    /* HAL_SPI return code */
/* MISO probe: IDR snapshots at different moments */
volatile uint32_t dbg_miso_cs_high = 0;   /* GPIOI IDR with CS high (idle) */
volatile uint32_t dbg_miso_cs_low  = 0;   /* GPIOI IDR with CS low (active) */
volatile uint32_t dbg_miso_after_clk = 0; /* GPIOI IDR after sending clock */
volatile uint32_t dbg_raw_rx_mode3 = 0;   /* tryRead with Mode 3 *//* USER CODE END PV */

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
  MX_TIM10_Init();
  MX_SPI2_Init();
  /* USER CODE BEGIN 2 */

  /* ---- Debug: announce start via UART ---- */
  {
      const char *msg = "[BU03] Starting init...\r\n";
      HAL_UART_Transmit(&huart1, (uint8_t *)msg, strlen(msg), 50);
  }

  /* ---- Hardware-level SPI2 diagnostic ---- */
  {
      /* Capture SPI2 peripheral registers */
      dbg_spi2_cr1  = SPI2->CR1;
      dbg_spi2_sr   = SPI2->SR;

      /* Capture GPIOB registers (PB12=CS, PB13=SCK, PB14=MISO, PB15=MOSI) */
      dbg_gpioi_idr   = GPIOB->IDR;
      dbg_gpioi_moder = GPIOB->MODER;
      dbg_gpioi_afrl  = GPIOB->AFR[1];  /* AFR[1] for PB8-PB15 */

      /* ---- SPI bus test: multiple read attempts with delays ---- */
      /* Probe 1: MISO level with CS high (idle) */
      HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_SET);
      HAL_Delay(1);
      dbg_miso_cs_high = GPIOB->IDR;

      /* Probe 2: MISO level with CS low (DW3000 should react) */
      HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_RESET);
      HAL_Delay(1);
      dbg_miso_cs_low = GPIOB->IDR;
      HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_SET);
      HAL_Delay(5);

      /* Attempt: Read DEV_ID with full-duplex TransmitReceive (Mode 0) */
      uint8_t tx_buf[5] = {0x00, 0x00, 0x00, 0x00, 0x00};  /* read header + 4 dummy */
      uint8_t rx_buf[5] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
      HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_RESET);
      HAL_StatusTypeDef ret = HAL_SPI_TransmitReceive(&hspi2, tx_buf, rx_buf, 5, 100);
      dbg_miso_after_clk = GPIOB->IDR;
      HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_SET);
      dbg_spi_hal_ret = (uint32_t)ret;
      dbg_raw_spi_rx = (uint32_t)rx_buf[1]
                     | ((uint32_t)rx_buf[2] << 8)
                     | ((uint32_t)rx_buf[3] << 16)
                     | ((uint32_t)rx_buf[4] << 24);

      /* Try SPI Mode 3 (CPOL=1, CPHA=1) in case DW3000 needs it */
      __HAL_SPI_DISABLE(&hspi2);
      uint32_t saved_cr1 = SPI2->CR1;
      SPI2->CR1 = (saved_cr1 | SPI_CR1_CPOL | SPI_CR1_CPHA);
      __HAL_SPI_ENABLE(&hspi2);
      uint8_t rx_m3[5] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
      HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_RESET);
      HAL_SPI_TransmitReceive(&hspi2, tx_buf, rx_m3, 5, 100);
      HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_SET);
      dbg_raw_rx_mode3 = (uint32_t)rx_m3[1]
                       | ((uint32_t)rx_m3[2] << 8)
                       | ((uint32_t)rx_m3[3] << 16)
                       | ((uint32_t)rx_m3[4] << 24);
      /* Restore Mode 0 */
      __HAL_SPI_DISABLE(&hspi2);
      SPI2->CR1 = saved_cr1;
      __HAL_SPI_ENABLE(&hspi2);

      /* UART report all diagnostics */
      int len = snprintf(uart_buf, sizeof(uart_buf),
          "[HW] CR1=0x%04lX SR=0x%04lX MODER=0x%08lX AFR=0x%08lX\r\n",
          (unsigned long)dbg_spi2_cr1, (unsigned long)dbg_spi2_sr,
          (unsigned long)dbg_gpioi_moder, (unsigned long)dbg_gpioi_afrl);
      HAL_UART_Transmit(&huart1, (uint8_t *)uart_buf, len, 100);

      len = snprintf(uart_buf, sizeof(uart_buf),
          "[HW] IDR: CShi=0x%04lX CSlo=0x%04lX afterCLK=0x%04lX\r\n",
          (unsigned long)dbg_miso_cs_high, (unsigned long)dbg_miso_cs_low,
          (unsigned long)dbg_miso_after_clk);
      HAL_UART_Transmit(&huart1, (uint8_t *)uart_buf, len, 100);

      len = snprintf(uart_buf, sizeof(uart_buf),
          "[HW] Mode0=0x%08lX Mode3=0x%08lX ret=%ld\r\n",
          (unsigned long)dbg_raw_spi_rx, (unsigned long)dbg_raw_rx_mode3,
          (unsigned long)dbg_spi_hal_ret);
      HAL_UART_Transmit(&huart1, (uint8_t *)uart_buf, len, 100);
  }

  dbg_init_step = 1;  /* about to call bu03_init */

  /* ---- Initialize BU03 UWB module ---- */
  bu03_status = bu03_init(&bu03_info);
  dbg_dev_id     = bu03_info.dev_id;
  dbg_error_code = (int)bu03_status;
  dbg_init_step  = (bu03_status == BU03_OK) ? 10 : -1;  /* 10=success, -1=fail */

  /* ---- Post-init hardware snapshot (GPIO now configured by bu03_init) ---- */
  dbg_spi2_cr1   = SPI2->CR1;
  dbg_spi2_sr    = SPI2->SR;
  dbg_gpioi_idr  = GPIOB->IDR;
  dbg_gpioi_moder = GPIOB->MODER;
  dbg_gpioi_afrl = GPIOB->AFR[1];  /* AFR[1] for PB8-PB15 */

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
  /* CH5, 6.8Mbps, PRF64, Preamble 64, 4z SFD, PAC8, code 9 */
#if (BU03_ROLE == 0)
  bu03_phy_cfg.pdoa_mode = BU03_PDOA_MODE_OFF;
#else
  bu03_phy_cfg.pdoa_mode = BU03_PDOA_MODE_1;  /* Anchor may use PDOA */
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
      /* Halt: blink red LED 100ms = config fail */
      while (1) {
          HAL_GPIO_TogglePin(LED_R_GPIO_Port, LED_R_Pin);
          HAL_Delay(100);
      }
  }

  {
      const char *msg = "[BU03] Configure OK! Starting ranging...\r\n";
      HAL_UART_Transmit(&huart1, (uint8_t *)msg, strlen(msg), 50);
  }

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
    if (bu03_status == BU03_OK && bu03_rng_result.valid) {
        /* Output distance via UART1 */
        int len = snprintf(uart_buf, sizeof(uart_buf),
                           "D:%.3f m A:%.1f deg\r\n",
                           bu03_rng_result.distance_m,
                           bu03_rng_result.angle_deg);
        HAL_UART_Transmit(&huart1, (uint8_t *)uart_buf, len, 50);
        HAL_GPIO_WritePin(LED_G_GPIO_Port, LED_G_Pin, GPIO_PIN_SET);
        HAL_GPIO_WritePin(LED_R_GPIO_Port, LED_R_Pin, GPIO_PIN_RESET);
    } else {
        HAL_GPIO_WritePin(LED_G_GPIO_Port, LED_G_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(LED_R_GPIO_Port, LED_R_Pin, GPIO_PIN_SET);
    }
    HAL_Delay(RANGING_INTERVAL_MS);

#else
    /* ---- ANCHOR: Wait for Poll, respond ---- */
    bu03_status = bu03_anchor_respond_twr(&bu03_rng_cfg, &bu03_rng_result);
    if (bu03_status == BU03_OK && bu03_rng_result.valid) {
        if (bu03_rng_cfg.pdoa_enabled) {
            int len = snprintf(uart_buf, sizeof(uart_buf),
                               "PDOA:%.4f rad  Angle:%.1f deg\r\n",
                               bu03_rng_result.pdoa_rad,
                               bu03_rng_result.angle_deg);
            HAL_UART_Transmit(&huart1, (uint8_t *)uart_buf, len, 50);
        }
        HAL_GPIO_TogglePin(LED_B_GPIO_Port, LED_B_Pin);
    } else {
        bu03_force_idle();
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
