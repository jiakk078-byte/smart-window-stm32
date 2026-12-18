/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2022 STMicroelectronics.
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
#include "adc.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "./HAL/key/key.h"
#include "./HAL/OLED/OLED_NEW.H"
#include "./HAL/dht11/dht11.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
void Key_function(void);								//按键函数
void Monitor_function(void);						//监测函数
void Display_function(void);						//显示函数
void Manage_function(void);							//处理函数
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define BEEP(a) (a?HAL_GPIO_WritePin(BEEP_GPIO_Port, BEEP_Pin, GPIO_PIN_SET):HAL_GPIO_WritePin(BEEP_GPIO_Port, BEEP_Pin, GPIO_PIN_RESET)) 
#define BODY_IR HAL_GPIO_ReadPin(BODY_IR_GPIO_Port,BODY_IR_Pin)
uint8_t USART1_TX_BUF[200];
#define u1_printf(...)  HAL_UART_Transmit(&huart1,USART1_TX_BUF,sprintf((char *)USART1_TX_BUF,__VA_ARGS__),0xffff)

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
uint8_t key_num,flag_display;         //按键与显示变量
uint16_t time_1ms,time_500ms;         //计时变量1ms,500ms

//多通道数据获取
uint8_t adc_ch;   //adc的个数
uint32_t adc_buf[2];//adc数值的存储数组

uint8_t rain, wind;											//雨量、风速变量
uint8_t rain_max = 20, wind_max = 7,temp_min=10;		//雨量、风速阈值
uint16_t temp,humi;
uint8_t time_start;										//开始计时标志位
uint16_t set_time = 5;										//设置时间变量
uint16_t time_ms, time_s;								//时间模式计时变量

uint8_t mode;                           //模式标志位
uint8_t flag_window;								//窗户标志位
uint8_t beep_flag=1;

uint8_t Motor_Status;//步进电机状态变量
uint16_t Motor_Num;//步进电机计数变量
uint8_t const Motor_Buf[8] = {0x01, 0x03, 0x02, 0x06, 0x04, 0x0c, 0x08, 0x09};//步进电机步数数组

//串口2的数据获取
uint8_t uart1_value;      //串口传的单个数据
//串口的储存数组，串口的接收时间，串口存值的数量
uint8_t uart1_buf[36],uart1_time,uart1_num;
uint8_t uart1_rx_flag;//串口的获取值的标志位
uint8_t uart_num;												//蓝牙指令
uint16_t time_msec,time_2sec;         			//计时变量ms,2s
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/*******************
    作者：特纳斯电子
    网站：https://www.mcude.com
    联系方式：46580829(QQ)
    淘宝店铺：特纳斯电子
  * 函数功能: 一次完整的ADC数据传输
  * 输入参数: 无
  * 返 回 值: adc的数值存储区域adc_buf[]
  * 说    明：adc_buf uint32_t;
  *****************************/
uint16_t dong_get_adc(){
    //开启ADC1
  HAL_ADC_Start(&hadc1);
    //等待ADC转换完成，超时为100ms
    HAL_ADC_PollForConversion(&hadc1,100);
    //判断ADC是否转换成功
    if(HAL_IS_BIT_SET(HAL_ADC_GetState(&hadc1),HAL_ADC_STATE_REG_EOC)){
         //读取值
       return HAL_ADC_GetValue(&hadc1);
    }
    return 0;
}

/****
*******按键设置函数
*****/
void Key_function(void)
{
	key_num = Chiclet_Keyboard_Scan();	//按键扫描
	if(key_num != 0 || uart_num != 0)										//有按键按下
	{
		if(uart_num != 0)
		{
			key_num = uart_num;
			uart_num = 0;
		}
		
		switch(key_num)
		{
			case 1:													//按键1，切换界面
				flag_display++;
				if(flag_display >= 5)					//一共5个界面
					flag_display = 0;
				OLED_Clear();									//按一下，清屏一次
			break;

			case 2:													//按键2，不同界面有不同的作用
				if(flag_display == 0)
					(beep_flag == 1) ? (beep_flag = 0) : (beep_flag = 1);
				if(flag_display == 1 )
					temp_min++;
				if(flag_display == 2 && wind_max < 15)
					wind_max++;
				if(flag_display == 3 && rain_max < 99)
					rain_max++;
				if(flag_display == 4 && set_time < 100)
					set_time++;
			break;

			case 3:													//按键3，不同的界面有不同的作用
				if(flag_display == 0)
					(mode == 2) ? (mode = 0) : (mode++);
				if(flag_display == 1)
				{
					if(temp_min>1)
						temp_min--;
				}
				if(flag_display == 2 && wind_max > 0)
				{
					if(wind_max>1)
						wind_max--;
				}
				if(flag_display == 3 && rain_max > 0)
				{
					if(rain_max>1)
						rain_max--;
				}
				if(flag_display == 4 && set_time > 5)
				{
					if(set_time>1)
						set_time--;
				}
			break;	
			case 4:													//按键4
				if(mode == 0)
					(flag_window == 0) ? (flag_window = 1) : (flag_window = 0);				
			break;

			default:
			break;
		}
	}
}

/****
*******监测函数
*****/
void Monitor_function(void)
{
	if(time_500ms == 1)															//每隔500ms获取一次烟雾值、雨量值以及风速值
	{
		time_500ms = 0;
		DHT11_Read_TempAndHumidity(&DHT11_Data);//调用获取温湿度函数	
		temp = DHT11_Data.temperature; //获取温度
		humi = DHT11_Data.humidity;    //获取湿度		
		
		for(adc_ch=0;adc_ch<2;adc_ch++){
			//分别存放通道1、2的ADC值
		adc_buf[adc_ch]=dong_get_adc();
		}
		wind = adc_buf[0]/4096.0*100;
		rain = 100 - adc_buf[1]/4096.0*100;
	}
	if(uart1_rx_flag == 1)								//接收到蓝牙指令
	{
		uart1_rx_flag = 0;
		switch(uart1_value)
		{
			case '1':													//蓝牙指令1，切换界面
				uart_num = 1;
			break;
			
			case '2':													//蓝牙指令2
				uart_num = 2;
			break;
			
			case '3':													//蓝牙指令3
				uart_num = 3;
			break;
			
			case '4':													//蓝牙指令4
				uart_num = 4;
			break;			
		}
	}	
	
}


/****
*******显示函数
*****/
void Display_function(void)
{
	switch(flag_display)								//根据不同的显示模式标志位，显示不同
	{
		case 0:	
			Oled_ShowCHinese(0,0,(uint8_t *)"温度");	
			Oled_ShowString(32,0,(uint8_t *)":");	
			OLED_Show_Temp(40,0,temp);
		
			Oled_ShowCHinese(0,2,(uint8_t *)"湿度");
			Oled_ShowString(32,2,(uint8_t *)":");
			OLED_Show_Humi(40,2,humi);
			if(flag_window==1)
				Oled_ShowCHinese(96,2,(uint8_t *)"开");
			else
				Oled_ShowCHinese(96,2,(uint8_t *)"关");
			
			Oled_ShowCHinese(0,4,(uint8_t *)"风速");
			Oled_ShowString(32,4,(uint8_t *)":");
			OLED_ShowNum(40,4,wind,2);
			if(BODY_IR==1)
				Oled_ShowString(96,4,(uint8_t *)"    ");
			else
				Oled_ShowCHinese(96,4,(uint8_t *)"有人");
		
		
			Oled_ShowCHinese(0,6,(uint8_t *)"雨量");
			Oled_ShowString(32,6,(uint8_t *)":");
			OLED_ShowNum(40,6,rain,2);
			if(mode == 0)
				Oled_ShowCHinese(96,6,(uint8_t *)"手动");
			else if(mode == 1)
				Oled_ShowCHinese(96,6,(uint8_t *)"自动");
			else if(mode == 2)
				Oled_ShowCHinese(96,6,(uint8_t *)"时间");
		break;

		case 1:															
			Oled_ShowCHinese(16,2,(uint8_t *)"设置温度阈值");
			OLED_ShowNum(56,4,temp_min,2);
		break;

		case 2:	
			Oled_ShowCHinese(16,2,(uint8_t *)"设置风速阈值");
			OLED_ShowNum(56,4,wind_max,2);		
		break;

		case 3:	
			Oled_ShowCHinese(16,2,(uint8_t *)"设置雨量阈值");
			OLED_ShowNum(56,4,rain_max,2);
		break;
		
		case 4:	
			Oled_ShowCHinese(16, 2, (uint8_t *)"设置打开时间");
			OLED_ShowNum(52,4,set_time,3);
		break;
	}
}


/****
*******处理函数
*****/
void Manage_function(void)
{
	if(flag_window == 1)													//打开窗户
	{
		if((Motor_Status & 0x40) == 0x00)	
			Motor_Status |= 0x81;		
	}
	if(flag_window == 0)																//关闭窗户
	{
		if(Motor_Status&0x40)
		{
			Motor_Status |= 0x80;
			Motor_Status &= ~0x41;
		}	
	}
	
	if(mode == 1)																																	//自动模式下
	{
		if( wind > wind_max || rain > rain_max||temp<temp_min*10)
			flag_window = 0;
		else
			flag_window = 1;
	}
	
	if(flag_window==0)
	{
		if(time_s >= set_time)
		{
			flag_window = 1;
			time_s=0;
		}
	}
	else
	{
		if(time_s >= set_time)
		{
			flag_window = 0;
			time_s=0;			
		}
	}
	if(beep_flag==1)
	{
		if(BODY_IR==0)
			BEEP(1);
		else
			BEEP(0);
	}
	else
	{
		BEEP(0);
	}

	if(time_2sec == 1)											//每2秒通过蓝牙给手机发送一次数据
	{
		time_2sec = 0;
		u1_printf("\r\n");
		u1_printf("温度:%.1f℃\r\n",temp/10.0);
		u1_printf("湿度:%d%%\r\n",humi);
		u1_printf("风速:%d\r\n",wind);
		u1_printf("雨量:%d\r\n",rain);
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
  MX_TIM1_Init();
  MX_USART1_UART_Init();
  MX_ADC1_Init();
  /* USER CODE BEGIN 2 */
  HAL_TIM_Base_Start_IT(&htim1);															//开启定时器1中断
  HAL_UART_Receive_IT(&huart1, &uart1_value, 1);							//开启串口1中断

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  OLED_Init();																								//OLED12864初始化
  OLED_Clear();																								//清屏
  DHT11_GPIO_Init();           //温湿度模块初始化
	
  while (1)
  {
    Key_function();							//按键函数
		Monitor_function();					//监测函数
		Display_function();					//显示函数
		Manage_function();					//处理函数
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
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI_DIV2;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL16;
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
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADC;
  PeriphClkInit.AdcClockSelection = RCC_ADCPCLK2_DIV6;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
	if(htim->Instance == htim1.Instance)		//定时器1触发中断
	{
		time_1ms++;
		if(time_1ms>= 500)
		{
			time_1ms= 0;
			time_500ms = 1;
		}
		
		if(Motor_Status & 0x80)//步进电机转动
		{
			if(Motor_Status & 0x01)
				Motor_Num++;
			else
				Motor_Num--;
			if(Motor_Num >= 330*8)
			{
				Motor_Status &= ~0x80;
				if(Motor_Status&0x01)//开门后
					Motor_Status |= 0x40;
			}
			GPIOB->ODR &= 0xff87;           //引脚状态
			GPIOB->ODR |= Motor_Buf[Motor_Num%8] << 3;
		}
		
		time_msec++;
		if(time_msec>= 2000)
		{
			time_msec= 0;
			time_2sec = 1;											//2s标志位
		}
		
		if(mode == 2)	
		{
			time_ms++;
			if(time_ms >= 1000)
			{
				time_ms = 0;
				time_s++;
			}			
		}
		else
		{
			time_ms=0;
			time_s=0;
		}
		
		
    //定时器中串口2处理过程
    if(uart1_num != 0) //串口接收到数据传来
		{
			uart1_time++;       //计时开始
			if(uart1_time >= 10)//一帧数据接受完成
			{
        //将标志位清零
				uart1_time = 0;   
				uart1_num = 0;
        //接收标志位置1
				uart1_rx_flag = 1;
			}
		}
	}
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
  if(huart->Instance == huart1.Instance)//串口1触发中断
	{
    //获取串口1的数据，uart1_value
		HAL_UART_Receive_IT(&huart1, &uart1_value, 1);
    //将数据存储到uart1_buf中
		uart1_buf[uart1_num++] = uart1_value;
		uart1_time = 0;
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
