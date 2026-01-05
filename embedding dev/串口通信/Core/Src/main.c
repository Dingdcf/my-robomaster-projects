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
#include "dma.h"
#include "tim.h"
#include "usart.h"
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
uint8_t rxByte;                      // ?????????
uint8_t uartDataBuf[16];             // ?? [??...] ??
uint8_t uartDataLen = 0;
uint8_t uartCmd = 0;
uint8_t uartChecksum = 0;
uint8_t uartDataCnt = 0;
typedef enum
{
    UART_WAIT_HEAD = 0,  // ?? 'a'
    UART_GET_CMD,        // ?????
    UART_GET_LEN,        // ???? N
    UART_GET_DATA,       // ?? N ?????
    UART_GET_CHECK       // ?????
} UartParseState;

volatile UartParseState uartState = UART_WAIT_HEAD;
volatile uint8_t uartFrameReady = 0;   // =1 ???????????
volatile uint8_t uartFrameError = 0;   // ? 0 ??????,??

/* ????????? */
uint8_t txData = 0x01;
uint8_t rxData = 0;

/* PWM / ?????(?????????) */
float g_pwmVoltage = 0.0f;        // ????? PWM ??
uint8_t g_breathPeriod = 3;       // ??? 3 s
uint8_t g_pwmFreqKHz   = 1;       // ??? 1 kHz

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
int Uart_AsciiToInt(uint8_t *data, uint8_t len, int *outVal)
{
    int val = 0;
    for (uint8_t i = 0; i < len; i++)
    {
        if (data[i] < '0' || data[i] > '9')
            return -1;  // ???
        val = val * 10 + (data[i] - '0');
    }
    *outVal = val;
    return 0;
}

/* ?????????(???????????????) */
void Uart_ParseByte(uint8_t b)
{
    switch (uartState)
    {
    case UART_WAIT_HEAD:
        if (b == 'a')            // ??
        {
            uartState = UART_GET_CMD;
            uartChecksum = 0;
            uartFrameError = 0;
        }
        else
        {
            // ???,???????????????(??)
        }
        break;

    case UART_GET_CMD:
        uartCmd = b;
        uartChecksum = b;        // ??????????
        uartState = UART_GET_LEN;
        break;

    case UART_GET_LEN:
        uartDataLen = b;
        uartChecksum += b;       // ???????
        uartDataCnt = 0;

        if (uartDataLen == 0)
        {
            uartState = UART_GET_CHECK;    // ?????????
        }
        else if (uartDataLen <= sizeof(uartDataBuf))
        {
            uartState = UART_GET_DATA;
        }
        else
        {
            // ?????
            uartFrameError = 1;
            uartState = UART_WAIT_HEAD;
        }
        break;

    case UART_GET_DATA:
        uartDataBuf[uartDataCnt++] = b;
        uartChecksum += b;

        if (uartDataCnt >= uartDataLen)
        {
            uartState = UART_GET_CHECK;
        }
        break;

    case UART_GET_CHECK:
        if (uartChecksum == b)
        {
            uartFrameReady = 1;   // ?????????
        }
        else
        {
            uartFrameError = 2;   // ????
        }
        uartState = UART_WAIT_HEAD;
        break;

    default:
        uartState = UART_WAIT_HEAD;
        break;
    }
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
  MX_TIM2_Init();
  MX_DMA_Init();
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */
HAL_UART_Receive_IT(&huart1, &rxByte, 1); 
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
if (uartFrameReady)
    {
        uartFrameReady = 0;

        /* ????,?????????(?????????????) */
        uint8_t cmd    = uartCmd;
        uint8_t len    = uartDataLen;
        uint8_t *pdata = uartDataBuf;

        char txBuf[32];
        uint16_t txLen = 0;

        /* ???? */
        if (cmd == '1')
        {
            /* 1:???? PWM ????,?? b + ???(????) */
            txLen = sprintf(txBuf, "b%.2f\r\n", g_pwmVoltage);
            HAL_UART_Transmit(&huart1, (uint8_t *)txBuf, txLen, 0xFFFF);
        }
        else if (cmd == '2')
        {
            /* 2:???????(1~15 ?) */
            int newPeriod = 0;
            if (Uart_AsciiToInt(pdata, len, &newPeriod) == 0 && newPeriod >= 1 && newPeriod <= 15)
            {
                g_breathPeriod = (uint8_t)newPeriod;
                // TODO: ?????????? PWM / ?????
                txLen = sprintf(txBuf, "ok\r\n");
                HAL_UART_Transmit(&huart1, (uint8_t *)txBuf, txLen, 0xFFFF);
            }
            else
            {
                txLen = sprintf(txBuf, "warn:period\r\n");   // ????
                HAL_UART_Transmit(&huart1, (uint8_t *)txBuf, txLen, 0xFFFF);
            }
        }
        else if (cmd == '3')
        {
            /* 3:?? PWM ??(1~5 kHz) */
            int newFreq = 0;
            if (Uart_AsciiToInt(pdata, len, &newFreq) == 0 && newFreq >= 1 && newFreq <= 5)
            {
                g_pwmFreqKHz = (uint8_t)newFreq;
                // TODO: ????? TIM4 ? PSC/ARR,????? newFreq kHz
                txLen = sprintf(txBuf, "ok\r\n");
                HAL_UART_Transmit(&huart1, (uint8_t *)txBuf, txLen, 0xFFFF);
            }
            else
            {
                txLen = sprintf(txBuf, "warn:freq\r\n");
                HAL_UART_Transmit(&huart1, (uint8_t *)txBuf, txLen, 0xFFFF);
            }
        }
        else if (cmd == '4')
        {
            /* 4:?? PWM ?? */
            g_breathPeriod = 3;
            g_pwmFreqKHz   = 1;
            // TODO: ? TIM4 ?????????????
            txLen = sprintf(txBuf, "ok\r\n");
            HAL_UART_Transmit(&huart1, (uint8_t *)txBuf, txLen, 0xFFFF);
        }
        else
        {
            /* ????? */
            txLen = sprintf(txBuf, "err:cmd\r\n");
            HAL_UART_Transmit(&huart1, (uint8_t *)txBuf, txLen, 0xFFFF);
        }
    }

    /* ???????????,???????? */
    if (uartFrameError)
    {
        char errBuf[32];
        uint16_t l = 0;
        if (uartFrameError == 1)
            l = sprintf(errBuf, "err:len\r\n");
        else if (uartFrameError == 2)
            l = sprintf(errBuf, "err:checksum\r\n");
        else
            l = sprintf(errBuf, "err:unknown\r\n");

        HAL_UART_Transmit(&huart1, (uint8_t *)errBuf, l, 0xFFFF);
        uartFrameError = 0;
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
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1)
    {
        Uart_ParseByte(rxByte);                        // ?????????
        HAL_UART_Receive_IT(&huart1, &rxByte, 1);      // ?????????
    }
}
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
