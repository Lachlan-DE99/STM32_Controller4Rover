/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file           : main.c
 * @brief          : Main program body for Wilma
 ******************************************************************************
 * @attention
 *
 * Copyright (c) 2025 STMicroelectronics.
 * All rights reserved.
 *
 * This software is licensed under terms that can be found in the LICENSE file
 * in the root directory of this software component.
 * If no LICENSE file comes with this software, it is provided AS-IS.
 *
 * UART2 - USB comms
 *
 * UART4 - HC12 comms
 *  PC12 - HC12 SET
 *
 * UART3 - LoRA comms
 *   PA8 - LoRA NRST
 *
 * ADC1: ch 0: X pos ch 1: Y pos
 * PA4  - JS_Sw
 *
 ******************************************************************************
 */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "adc.h"
#include "i2c.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include "liquidcrystal_i2c.h"
//#include "Heartbeat.h"
#include "usart_ringbuffer.h"
//#include "Display_Process.h"
#include "hc_12.h"
#include <stdbool.h>
//#include "Command_Process.h"
//#include "JoyStick.h"
//#include "LCD2004A.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define SW_PIN GPIO_PIN_4
#define SW_PORT GPIOA
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/

/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
uint16_t x_pos = 0, y_pos = 0; // for joystick
char distance[10];
char BatteryVolatage[10];
char Servo_Angle[10];

volatile bool button = false; // for the button
//Apparently adding Volatile is important?
// "Without volatile the compiler can cache the value and the main loop may never see the toggle."

char line1[30];
char line2[30]; // for lcd
char line3[30];
char line4[30]; // for lcd

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
void parseRover(const char *msg){
	if (sscanf(msg, "%9[^,],%9[^,],%9s",BatteryVolatage, distance, Servo_Angle)!=3){
		// leave previous values unchanged
		return;
	}
	//Consider possibly adding checks to make sure that is valid information, and filtering out
	//unnecessary information.
}
static double joystick_to_percent(uint32_t pos){
    // 0 -> 100, 2048 -> 0, 4096 -> -100
    return ((double)pos - 2048.0) / 2048.0 * -100.0;
}



void printtoLCD(uint16_t x_pos,uint16_t y_pos){
	snprintf(line1, sizeof(line1), "Battery %s V",BatteryVolatage);
	snprintf(line2, sizeof(line2), "Distance %s",distance);
	snprintf(line3, sizeof(line3), "Servo Angle %s",Servo_Angle);
	int x_pct = (int)joystick_to_percent(x_pos);
	int y_pct = (int)joystick_to_percent(y_pos);
	snprintf(line4, sizeof(line4), "Joystick x%d,y%d", x_pct, y_pct);


	// prints all the stuff to the lcd

	HD44780_Clear();
	HD44780_SetCursor(0,0);
	HD44780_PrintStr(line1);
	HD44780_SetCursor(0, 1);
	HD44780_PrintStr(line2);
	HD44780_SetCursor(0,2);
	HD44780_PrintStr(line3);
	HD44780_SetCursor(0,3);
	HD44780_PrintStr(line4);
	HAL_Delay(150);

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
  MX_ADC1_Init();
  MX_I2C1_Init();
  MX_TIM8_Init();
  MX_UART4_Init();
  MX_USART2_UART_Init();
  MX_USART3_UART_Init();
  MX_ADC2_Init();
  /* USER CODE BEGIN 2 */

  // for the LCD

   HD44780_Init(4);
   HD44780_Clear();
   HD44780_SetCursor(0,0);
   HD44780_PrintStr("HC-SR04");
   HAL_Delay(500);

	UART_ringbuffer_init(&huart2_ctx, &huart2, 512, 512);
	print(" \033[H\033[2J"); // VT100 command to clear the screen and put the cursor in the top left corner
	print("Wilma v1.0 %s %s\r\n\r\n", __DATE__, __TIME__);

	UART_ringbuffer_init(&huart4_ctx, &huart4, 1024, 256);
	HC12_init(&HC12_U4, &huart4_ctx, HC12_SET_GPIO_Port, HC12_SET_Pin);


  /* USER CODE END 2 */

  /* Initialize leds */
  BSP_LED_Init(LED2);

  /* Initialize USER push-button, will be used to trigger an interrupt each time it's pressed.*/
  BSP_PB_Init(BUTTON_USER, BUTTON_MODE_EXTI);

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
	  print("Wilma is Online\r\n");

	HAL_Delay(100);
    HC12_Check(&HC12_U4);



    while (1)
    {
        printtoLCD(x_pos, y_pos);

        HAL_ADC_Start(&hadc1);
        HAL_ADC_Start(&hadc2);
        if (HAL_ADC_PollForConversion(&hadc1, 10) == HAL_OK) x_pos = HAL_ADC_GetValue(&hadc1);
        if (HAL_ADC_PollForConversion(&hadc2, 10) == HAL_OK) y_pos = HAL_ADC_GetValue(&hadc2);
        HAL_ADC_Stop(&hadc1);
        HAL_ADC_Stop(&hadc2);

        print("%4u  %4u\r\n", x_pos, y_pos);

        static bool lastButton = false;
        if (button != lastButton) {
            lastButton = button;
            print(button ? "State: ON\r\n" : "State: OFF\r\n");
        }
        print("button=%d\r\n", button);

        // one and only one Tera Term check
        char cmd[32];
        uint16_t n = UART_GetLine(&huart2_ctx, (uint8_t *)cmd, sizeof(cmd));
        if (n > 0 && cmd[0] != '\0' && cmd[0] != '\r') {
            print("TT: [%s]\r\n", cmd);
            HC12_SendLine(&HC12_U4, cmd);
        }
        else {
            char msg[32];
            snprintf(msg, sizeof(msg), "%d,%d,%d", x_pos, y_pos, button);
            HC12_SendLine(&HC12_U4, msg);
        }

        char line[64];
        uint16_t len = UART_GetLine(&huart4_ctx, (uint8_t *)line, sizeof(line));
        if (len > 0) {
            print("RX: [%s]\r\n", line);
            parseRover(line);
        }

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

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 16;
  RCC_OscInitStruct.PLL.PLLN = 336;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV4;
  RCC_OscInitStruct.PLL.PLLQ = 2;
  RCC_OscInitStruct.PLL.PLLR = 2;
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


//void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin){
//    static uint32_t lastTick = 0;
//    if (GPIO_Pin == GPIO_PIN_4)
//    {
//        uint32_t now = HAL_GetTick();
//        if (HAL_GPIO_ReadPin(SW_PORT, SW_PIN) == GPIO_PIN_RESET &&
//                    (now - lastTick) > 100)
//                {
//					button = !button;
//					lastTick = now;
//					BSP_LED_Toggle(LED2);
//
//        }
//    }
//}
	void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
	{
	    static uint32_t lastTick = 0;

	    if (GPIO_Pin == SW_PIN) {
	        uint32_t now = HAL_GetTick();

	        if (HAL_GPIO_ReadPin(SW_PORT, SW_PIN) == GPIO_PIN_RESET &&
	            (now - lastTick) > 100)
	        {
	            button = !button;
	            lastTick = now;
	            BSP_LED_Toggle(LED2);
	        }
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
#ifdef USE_FULL_ASSERT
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
