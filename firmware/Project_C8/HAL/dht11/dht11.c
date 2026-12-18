
/**********************************
作者：特纳斯电子
网站：https://www.mcude.com
联系方式：46580829(QQ)
淘宝店铺：特纳斯电子
**********************************/

/*---- 头文件 ----------------------------------------------------------------*/
#include "./HAL/dht11/dht11.h"
#include "./HAL/delay/delay.h"

DHT11_Data_TypeDef DHT11_Data;

static void GPIO_SETOUT(void);
static void GPIO_SETIN(void);
static uint8_t DHT11_Check(void);
static void DHT11_Rst(void);

//-----------------------------------
void dht11_dat(unsigned char a)
{
	if(a)
	{
		HAL_GPIO_WritePin(DHT11_DAT_PORT, DHT11_DAT_PIN, GPIO_PIN_SET);
	}
	else
	{
		HAL_GPIO_WritePin(DHT11_DAT_PORT, DHT11_DAT_PIN, GPIO_PIN_RESET);
	}
	
}
unsigned char dht11_dat_read(void)
{
	return HAL_GPIO_ReadPin(DHT11_DAT_PORT, DHT11_DAT_PIN);
}


//初始化DHT11
uint8_t DHT11_GPIO_Init(void)
{
  
  GPIO_InitTypeDef GPIO_InitStruct;
	
  //引脚时钟使能
	DHT11_DAT_GPIO_CLK_ENABLE();
	
  /* 串口外设功能GPIO配置 */
  GPIO_InitStruct.Pin = DHT11_DAT_PIN;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(DHT11_DAT_PORT, &GPIO_InitStruct); 

	DHT11_Rst();//发送开始信号
	
	return DHT11_Check();//检测DHT11的响应
}

/**********************************************
函数名：static void DHT11_Rst(void)
参数说明：无
返回值：无
函数作用：主机发送开始信号
***********************************************/
//这是它的物理工作原理，根据原理拉高或拉低它的引脚来唤醒dht11
static void DHT11_Rst(void)     
{                 
	GPIO_SETOUT();											//配置成输出模式
	dht11_dat(0);//GPIO_ResetBits(DHT11_IO,DHT11_PIN); //拉低数据线
	HAL_Delay(20);    										//拉低至少18ms
	dht11_dat(1);//GPIO_SetBits(DHT11_IO,DHT11_PIN); 	//拉高数据线 
	delay_us(30);     									//主机拉高20~40us
}





/**********************************************
函数名：static void GPIO_SETOUT(void)
参数说明：无
返回值：无
函数作用：配置IO口为推挽输出模式
***********************************************/
static void GPIO_SETOUT(void)
{
	GPIO_InitTypeDef GPIO_InitStruct;
	
  /* 串口外设功能GPIO配置 */
  GPIO_InitStruct.Pin = DHT11_DAT_PIN;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(DHT11_DAT_PORT, &GPIO_InitStruct); 
	
}


/**********************************************
函数名：static void GPIO_SETIN(void)
参数说明：无
返回值：无
函数作用：配置IO口为上拉模式
***********************************************/
static void GPIO_SETIN(void)
{
	GPIO_InitTypeDef GPIO_InitStruct;
  
  /* 串口外设功能GPIO配置 */
  GPIO_InitStruct.Pin   = DHT11_DAT_PIN;
  GPIO_InitStruct.Mode  = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull  = GPIO_PULLUP;
  HAL_GPIO_Init(DHT11_DAT_PORT, &GPIO_InitStruct);
}


/**********************************************
函数名：static uint8_t DHT11_Check(void)
参数说明：无
返回值：检测到回应-->返回1，否则0
函数作用：检测DHT11的响应信号
***********************************************/
static uint8_t DHT11_Check(void) 	   
{   
	uint8_t retry=0;
	GPIO_SETIN();			//设置为输入模式	
	
  //while (!GPIO_ReadInputDataBit(DHT11_IO,DHT11_PIN) && retry<100)//DHT11会拉低40~50us
	while (!dht11_dat_read() && retry<100)//DHT11会拉低40~50us
	{
		retry++;
		delay_us(1);
	}
	if(retry >= 100)	//超时未响应/未收到开始信号，退出检测
		return 0;
	else 
		retry = 0;
  //while (GPIO_ReadInputDataBit(DHT11_IO,DHT11_PIN) && retry<100)//DHT11拉低后会再次拉高40~50us
	while (dht11_dat_read() && retry<100)//DHT11拉低后会再次拉高40~50us		
	{
		retry++;
		delay_us(1);
	}
	if(retry>=100)		//超时，DHT11工作出错，退出检测
		return 0;
	return 1;					//设备正常响应，可以正常工作
}


/**********************************************
函数名：static uint8_t DHT11_Read_Bit(void)
参数说明：无
返回值：返回从DHT11上读取的一个Bit数据
函数作用：从DHT11上读取一个Bit数据
***********************************************/
static uint8_t DHT11_Read_Bit(void)
{
 	uint8_t retry = 0;
	//DHT11的Bit开始信号为12-14us低电平
	//while(GPIO_ReadInputDataBit(DHT11_IO,DHT11_PIN) && retry<100)//等待变为低电平(等待Bit开始信号)
	while(dht11_dat_read() && retry<100)//等待变为低电平(等待Bit开始信号)	
	{
		retry++;
		delay_us(1);
	}
	retry = 0;
	//while(!GPIO_ReadInputDataBit(DHT11_IO,DHT11_PIN) && retry<100)//等待变高电平（代表数据开始传输）
	while(!dht11_dat_read() && retry<100)//等待变高电平（代表数据开始传输）
	{
		retry++;
		delay_us(1);
	}
	delay_us(40);//等待40us
	//0信号为26-28us，1信号则为116-118us,所以说超过30us去读取引脚状态就可以知道传输的值了
	//if(GPIO_ReadInputDataBit(DHT11_IO,DHT11_PIN)) return 1;
	if(dht11_dat_read()) return 1;	
	else return 0;		   
}


/***********************************************************************
函数名：static uint8_t DHT11_Read_Byte(void)
参数说明：无
返回值：返回从DHT11上读取的一个byte数据
函数作用：从DHT11上读取一个byte数据
************************************************************************/
static uint8_t DHT11_Read_Byte(void)    
{        
  uint8_t i,dat;
  dat=0;
	
	for (i=0;i<8;i++) 
	{
   	dat<<=1; 
	  dat|=DHT11_Read_Bit();
  }	
	
  return dat;
}

/**************************************************************************
函数名：uint8_t DHT11_Read_Data(uint8_t *temp,uint8_t *humi)
参数说明：temp:用于存放温度值(范围:0~50°)，humi:用于存放湿度值(范围:20%~90%)
返回值：1：成功读取数据，0：读取数据出错
函数作用：从DHT11上读取温湿度数据（这里省略小数值）
***************************************************************************/
uint8_t DHT11_Read_TempAndHumidity(DHT11_Data_TypeDef * DHT11_Data)
{        
 	uint8_t buf[5];
	uint8_t i;
	DHT11_Rst();
	if(DHT11_Check()==1)	//设备响应正常
	{
		for(i=0;i<5;i++)//读取40位数据
		{
			buf[i]=DHT11_Read_Byte();
		}
		if(((buf[0]+buf[1]+buf[2]+buf[3])&0xFF)==buf[4])//进行校验
		{
//			*humi=buf[0];
//			*temp=buf[2];
			
			DHT11_Data->humidity=(buf[0]*10+buf[1])/10;
			DHT11_Data->temperature=buf[2]*10+buf[3];
		}
	}else return 0;		//设备未成功响应，返回0
	return 1;					//读取数据成功返回1
}
