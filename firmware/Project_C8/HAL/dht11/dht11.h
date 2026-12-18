/**********************************
作者：特纳斯电子
网站：https://www.mcude.com
联系方式：46580829(QQ)
淘宝店铺：特纳斯电子
**********************************/
#ifndef __ONEWIRE_DHT11_H__
#define	__ONEWIRE_DHT11_H__

/* 包含头文件 ----------------------------------------------------------------*/
#include "stm32f1xx_hal.h"

/* 变量定义 ------------------------------------------------------------------*/
typedef struct
{
  uint16_t    humidity;       //实际湿度
  uint16_t   temperature;     //实际温度  
}DHT11_Data_TypeDef;

extern DHT11_Data_TypeDef DHT11_Data;

/* 宏定义 --------------------------------------------------------------------*/
#define DHT11_DAT_GPIO_CLK_ENABLE()             __HAL_RCC_GPIOA_CLK_ENABLE()
#define DHT11_DAT_PORT                          GPIOA

#define DHT11_DAT_PIN                           GPIO_PIN_7


/* 函数声明 ------------------------------------------------------------------*/
uint8_t DHT11_GPIO_Init(void);
uint8_t DHT11_Read_TempAndHumidity(DHT11_Data_TypeDef * DHT11_Data);


//使用方法

//DHT11_Read_TempAndHumidity(&DHT11_Data);//调用获取温湿度函数
#endif /* __ONEWIRE_DHT11_H__ */
