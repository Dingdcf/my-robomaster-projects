/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.</center></h2>
  *
  * This software component is licensed by ST under BSD 3-Clause license,
  * the "License"; You may not use this file except in compliance with the
  * License. You may obtain a copy of the License at:
  *                        opensource.org/licenses/BSD-3-Clause
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "tim.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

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
#define KEY_EVENT_NONE    0
#define KEY_EVENT_SINGLE  1
#define KEY_EVENT_DOUBLE  2
#define KEY_EVENT_LONG    3

/* ????(??:ms) */
#define KEY_DEBOUNCE_TIME   20     // ????
#define KEY_LONG_TIME       1000   // ??????:1s
#define KEY_DOUBLE_GAP      400    // ????????:400ms
uint8_t breath_enable = 0;

/**
  * @brief  ????????(???)
  * @note   PA0 ??,??=0,??=1
  */
static uint8_t Key_GetStableLevel(void)
{
    uint8_t raw = HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0);  // ????

    static uint8_t last_raw      = 1;   // ??????????
    static uint8_t stable_level  = 1;   // ?????????
    static uint32_t change_tick  = 0;   // ????????

    if (raw != last_raw)
    {
        last_raw = raw;
        change_tick = HAL_GetTick();    // ??????
    }

    if (HAL_GetTick() - change_tick >= KEY_DEBOUNCE_TIME)
    {
        stable_level = raw;             // ??????,????
    }

    return stable_level;                // 0=??,1=??
}

/**
  * @brief  ??????(??/??/??)
  * @retval KEY_EVENT_xxx
  */
uint8_t Key_ScanEvent(void)
{
    uint32_t now = HAL_GetTick();
    uint8_t level = Key_GetStableLevel();   // ??????:0=??,1=??

    static uint8_t level_last     = 1;      // ???????
    static uint32_t press_tick    = 0;      // ??????
    static uint8_t click_pending  = 0;      // ????????????
    static uint32_t pending_tick  = 0;      // ????????

    uint8_t event = KEY_EVENT_NONE;

    /* ????:??->??(???),??->??(???) */

    // ??(1) -> ??(0):????????
    if (level_last == 1 && level == 0)
    {
        press_tick = now;
    }

    // ??(0) -> ??(1):??????????
    if (level_last == 0 && level == 1)
    {
        uint32_t hold_time = now - press_tick;

        if (hold_time >= KEY_LONG_TIME)
        {
            // ??:?????????,??????
            click_pending = 0;
            event = KEY_EVENT_LONG;
        }
        else
        {
            // ??:????????????
            if (!click_pending)
            {
                // ???????? ? ?????????
                click_pending = 1;
                pending_tick = now;
            }
            else
            {
                // ?????????,??????
                if (now - pending_tick <= KEY_DOUBLE_GAP)
                {
                    // ?????????? ? ????
                    click_pending = 0;
                    event = KEY_EVENT_DOUBLE;
                }
                else
                {
                    // ????,??????????????;????????
                    click_pending = 1;
                    pending_tick = now;
                }
            }
        }
    }

    // ????:????????????????????
    if (click_pending && (now - pending_tick > KEY_DOUBLE_GAP))
    {
        click_pending = 0;
        event = KEY_EVENT_SINGLE;
    }

    level_last = level;
    return event;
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
  MX_TIM4_Init();
  /* USER CODE BEGIN 2 */
HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_SET);

// ??? TIM4_CH1 ? PWM,????
HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_1);

// ??? PB6 ?? 70% ?????
__HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_1, 700);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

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
/*void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM4)
    {
        // ??? CH1 ?? 50% ???
        __HAL_TIM_SET_COMPARE(htim, TIM_CHANNEL_1, 500);
    }
}*/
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

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
