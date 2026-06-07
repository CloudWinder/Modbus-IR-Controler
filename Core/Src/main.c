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
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "key.h"
#include "ir/ir_core.h"
#include "ir/ir_midea.h"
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
  MX_TIM2_Init();
  MX_TIM3_Init();
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */
  printf("=== Modbus IR Controller Started ===\r\n");
  IR_Core_Init();
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
        KeyEvent evt;
        static IR_MideaAC_t ac;

        /* KEY1: three tests */
        evt = Key_GetEvent(KEY_1);
        switch (evt)
        {
        case EVENT_CLICK:
            printf("KEY1: Power Off (hardcoded)\r\n");
            IR_MideaAC_Send(0xB24D7B84E01FULL, 0);
            printf("OK\r\n");
            break;

        case EVENT_DOUBLE_CLICK:
            printf("KEY1: Auto 25C ON (via Encode)\r\n");
            IR_MideaAC_Init(&ac);
            IR_MideaAC_SetPower(&ac, true);
            IR_MideaAC_SetMode(&ac, MIDEA_MODE_AUTO);
            IR_MideaAC_SetFan(&ac, MIDEA_FAN_AUTO);
            IR_MideaAC_SetTemp(&ac, 28);
            {
                uint64_t dbg_state = IR_MideaAC_Encode(&ac);
                printf("TX State: %012llX\r\n", dbg_state);
            }
            IR_MideaAC_SendState(&ac, 0);
            printf("OK\r\n");
            break;

        case EVENT_LONG_PRESS:
            printf("KEY1: Cool 18C High (via Encode)\r\n");
            IR_MideaAC_Init(&ac);
            IR_MideaAC_SetPower(&ac, true);
            IR_MideaAC_SetMode(&ac, MIDEA_MODE_COOL);
            IR_MideaAC_SetFan(&ac, MIDEA_FAN_HIGH);
            IR_MideaAC_SetTemp(&ac, 18);
            {
                uint64_t dbg_state = IR_MideaAC_Encode(&ac);
                printf("TX State: %012llX\r\n", dbg_state);
            }
            IR_MideaAC_SendState(&ac, 0);
            printf("OK\r\n");
            break;

        default:
            break;
        }

                /* KEY2: raw replay */
        evt = Key_GetEvent(KEY_2);
          if (evt == EVENT_CLICK)
          {
              printf("KEY2: Capture replay (199 items)\r\n");
              IR_Mark(4527); IR_Space(4274);
              IR_Mark(668); IR_Space(1543); IR_Mark(661); IR_Space(458); IR_Mark(662); IR_Space(1549);
              IR_Mark(626); IR_Space(1584); IR_Mark(623); IR_Space(499); IR_Mark(618); IR_Space(523);
              IR_Mark(571); IR_Space(1640); IR_Mark(567); IR_Space(554); IR_Mark(566); IR_Space(554);
              IR_Mark(565); IR_Space(1646); IR_Mark(565); IR_Space(555); IR_Mark(564); IR_Space(556);
              IR_Mark(564); IR_Space(1647); IR_Mark(564); IR_Space(1645); IR_Mark(564); IR_Space(556);
              IR_Mark(563); IR_Space(1648); IR_Mark(563); IR_Space(557); IR_Mark(564); IR_Space(556);
              IR_Mark(563); IR_Space(1647); IR_Mark(563); IR_Space(1647); IR_Mark(563); IR_Space(1647);
              IR_Mark(563); IR_Space(1647); IR_Mark(563); IR_Space(1647); IR_Mark(563); IR_Space(1647);
              IR_Mark(563); IR_Space(1647); IR_Mark(562); IR_Space(1648); IR_Mark(563); IR_Space(558);
              IR_Mark(562); IR_Space(558); IR_Mark(562); IR_Space(558); IR_Mark(562); IR_Space(558);
              IR_Mark(562); IR_Space(558); IR_Mark(561); IR_Space(559); IR_Mark(562); IR_Space(559);
              IR_Mark(560); IR_Space(1649); IR_Mark(563); IR_Space(558); IR_Mark(561); IR_Space(1672);
              IR_Mark(537); IR_Space(583); IR_Mark(537); IR_Space(583); IR_Mark(538); IR_Space(582);
              IR_Mark(538); IR_Space(582); IR_Mark(538); IR_Space(1672); IR_Mark(538); IR_Space(582);
              IR_Mark(537); IR_Space(1673); IR_Mark(537); IR_Space(584); IR_Mark(537); IR_Space(1673);
              IR_Mark(536); IR_Space(1673); IR_Mark(537); IR_Space(1674); IR_Mark(537); IR_Space(1673);
              IR_Mark(536); IR_Space(5324);
              IR_Mark(4364); IR_Space(4436);
              IR_Mark(512); IR_Space(1698); IR_Mark(536); IR_Space(584); IR_Mark(514); IR_Space(1696);
              IR_Mark(512); IR_Space(1698); IR_Mark(512); IR_Space(609); IR_Mark(512); IR_Space(608);
              IR_Mark(511); IR_Space(1699); IR_Mark(511); IR_Space(609); IR_Mark(511); IR_Space(609);
              IR_Mark(511); IR_Space(1699); IR_Mark(511); IR_Space(609); IR_Mark(511); IR_Space(609);
              IR_Mark(511); IR_Space(1699); IR_Mark(511); IR_Space(1699); IR_Mark(510); IR_Space(610);
              IR_Mark(511); IR_Space(1700); IR_Mark(510); IR_Space(609); IR_Mark(511); IR_Space(610);
              IR_Mark(510); IR_Space(1700); IR_Mark(510); IR_Space(1699); IR_Mark(511); IR_Space(1699);
              IR_Mark(511); IR_Space(1700); IR_Mark(510); IR_Space(1700); IR_Mark(510); IR_Space(1700);
              IR_Mark(510); IR_Space(1700); IR_Mark(510); IR_Space(1700); IR_Mark(510); IR_Space(610);
              IR_Mark(509); IR_Space(612); IR_Mark(509); IR_Space(610); IR_Mark(510); IR_Space(610);
              IR_Mark(511); IR_Space(610); IR_Mark(509); IR_Space(611); IR_Mark(509); IR_Space(611);
              IR_Mark(510); IR_Space(1700); IR_Mark(510); IR_Space(610); IR_Mark(509); IR_Space(1701);
              IR_Mark(509); IR_Space(611); IR_Mark(509); IR_Space(611); IR_Mark(509); IR_Space(611);
              IR_Mark(509); IR_Space(612); IR_Mark(508); IR_Space(1702); IR_Mark(508); IR_Space(612);
              IR_Mark(508); IR_Space(1702); IR_Mark(507); IR_Space(637); IR_Mark(483); IR_Space(1728);
              IR_Mark(483); IR_Space(1703); IR_Mark(506); IR_Space(1728); IR_Mark(483); IR_Space(1727);
              IR_Mark(483);  /* item 198: final mark (no matching space) */
              printf("OK\r\n");
          }

    /* USER CODE BEGIN 3 */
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

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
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

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1) { }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef USE_FULL_ASSERT
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* USER CODE END 6 */
}
#endif



