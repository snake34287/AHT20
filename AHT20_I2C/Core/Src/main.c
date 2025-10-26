/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2024 STMicroelectronics.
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
#include "i2c.h"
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
uint8_t uart_tx_buffer[100];
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
uint8_t AHT20_Init(void);
uint8_t AHT20_ReadStatus(void);
uint8_t AHT20_ReadData(float *temperature, float *humidity);
void UART_SendString(char *str);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/**
  * @brief 初始化AHT20传感器
  * @retval 1: 成功, 0: 失败
  */
uint8_t AHT20_Init(void)
{
    uint8_t cmd[3] = {AHT20_CMD_INIT, 0x08, 0x00};
    
    if(HAL_I2C_Master_Transmit(&hi2c1, AHT20_ADDRESS << 1, cmd, 3, 100) != HAL_OK)
    {
        return 0;
    }
    
    HAL_Delay(100);
    return 1;
}

/**
  * @brief 读取AHT20状态
  * @retval 状态字节
  */
uint8_t AHT20_ReadStatus(void)
{
    uint8_t status;
    if(HAL_I2C_Master_Receive(&hi2c1, AHT20_ADDRESS << 1, &status, 1, 100) != HAL_OK)
    {
        return 0xFF;
    }
    return status;
}

/**
  * @brief 读取温湿度数据
  * @param temperature: 温度值指针
  * @param humidity: 湿度值指针
  * @retval 1: 成功, 0: 失败
  */
uint8_t AHT20_ReadData(float *temperature, float *humidity)
{
    uint8_t data[6];
    uint8_t cmd[3] = {AHT20_CMD_MEASURE, 0x33, 0x00};
    
    // 发送测量命令
    if(HAL_I2C_Master_Transmit(&hi2c1, AHT20_ADDRESS << 1, cmd, 3, 100) != HAL_OK)
    {
        return 0;
    }
    
    // 等待测量完成
    HAL_Delay(80);
    
    // 读取6字节数据
    if(HAL_I2C_Master_Receive(&hi2c1, AHT20_ADDRESS << 1, data, 6, 100) != HAL_OK)
    {
        return 0;
    }
    
    // 检查数据有效性
    if(data[0] & 0x80)
    {
        return 0;
    }
    
    // 转换湿度数据
    uint32_t hum_raw = ((uint32_t)data[1] << 12) | ((uint32_t)data[2] << 4) | ((uint32_t)data[3] >> 4);
    *humidity = (float)hum_raw * 100.0f / 1048576.0f;
    
    // 转换温度数据
    uint32_t temp_raw = ((uint32_t)(data[3] & 0x0F) << 16) | ((uint32_t)data[4] << 8) | data[5];
    *temperature = (float)temp_raw * 200.0f / 1048576.0f - 50.0f;
    
    return 1;
}

/**
  * @brief 串口发送字符串
  * @param str: 要发送的字符串
  */
void UART_SendString(char *str)
{
    HAL_UART_Transmit(&huart1, (uint8_t*)str, strlen(str), 1000);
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
  MX_I2C1_Init();
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */

  // 等待传感器稳定
  HAL_Delay(100);
  
  // 初始化AHT20传感器
  while(!AHT20_Init())
  {
    UART_SendString("AHT20 Initialization Failed! Retrying...\r\n");
    HAL_Delay(1000);
  }
  
  UART_SendString("AHT20 Temperature & Humidity Monitor Started\r\n");

  float temperature, humidity;
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    if(AHT20_ReadData(&temperature, &humidity))
    {
        sprintf((char*)uart_tx_buffer, "Temperature: %.2f C, Humidity: %.2f%%\r\n", temperature, humidity);
        UART_SendString((char*)uart_tx_buffer);
    }
    else
    {
        UART_SendString("Failed to read sensor data\r\n");
    }
    
    HAL_Delay(2000); // 每隔2秒采集一次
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
  * where the assert_param error has occurred.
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