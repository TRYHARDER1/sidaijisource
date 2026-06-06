/*********************************************************************
 * 文件名  ：led.c
 * 描述    ：led 应用函数库
 *          
 * 实验平台：基于STM32F107VCT6 开发板
 * 硬件连接：-----------------
 *          |   PE13 - LED1   |
 *          |   PE14 - LED2   |
 *          |   PE15 - LED3   |
 *           ----------------- 
 * 库版本  ：V1.2.1 		
***********************************************************************/
#include "main.h"

/***************  配置液压控制用到的I/O口 *******************/

//KI test
/* KI1 -> PA8  KI2 -> PD2  KI3 -> PD3  KI4 -> PD4 */
#define KI1_PORT GPIOA
#define KI1_PIN  GPIO_Pin_8
#define KI2_PORT GPIOD
#define KI2_PIN  GPIO_Pin_4
#define KI3_PORT GPIOD
#define KI3_PIN  GPIO_Pin_3
#define KI4_PORT GPIOD
#define KI4_PIN  GPIO_Pin_2


/* 高位字节的CRC 值*/
static const uint8_t aucCRCHi[] = {
    0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41,
    0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40,
    0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41,
    0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41,
    0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41,
    0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40,
    0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40,
    0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40,
    0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41,
    0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40,
    0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41,
    0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 
    0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41,
    0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 
    0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41,
    0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41,
    0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41, 
    0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40,
    0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41,
    0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41,
    0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41,
    0x00, 0xC1, 0x81, 0x40
};

/* 低位字节的CRC 值*/
static const uint8_t aucCRCLo[] = {
    0x00, 0xC0, 0xC1, 0x01, 0xC3, 0x03, 0x02, 0xC2, 0xC6, 0x06, 0x07, 0xC7,
    0x05, 0xC5, 0xC4, 0x04, 0xCC, 0x0C, 0x0D, 0xCD, 0x0F, 0xCF, 0xCE, 0x0E,
    0x0A, 0xCA, 0xCB, 0x0B, 0xC9, 0x09, 0x08, 0xC8, 0xD8, 0x18, 0x19, 0xD9,
    0x1B, 0xDB, 0xDA, 0x1A, 0x1E, 0xDE, 0xDF, 0x1F, 0xDD, 0x1D, 0x1C, 0xDC,
    0x14, 0xD4, 0xD5, 0x15, 0xD7, 0x17, 0x16, 0xD6, 0xD2, 0x12, 0x13, 0xD3,
    0x11, 0xD1, 0xD0, 0x10, 0xF0, 0x30, 0x31, 0xF1, 0x33, 0xF3, 0xF2, 0x32,
    0x36, 0xF6, 0xF7, 0x37, 0xF5, 0x35, 0x34, 0xF4, 0x3C, 0xFC, 0xFD, 0x3D,
    0xFF, 0x3F, 0x3E, 0xFE, 0xFA, 0x3A, 0x3B, 0xFB, 0x39, 0xF9, 0xF8, 0x38, 
    0x28, 0xE8, 0xE9, 0x29, 0xEB, 0x2B, 0x2A, 0xEA, 0xEE, 0x2E, 0x2F, 0xEF,
    0x2D, 0xED, 0xEC, 0x2C, 0xE4, 0x24, 0x25, 0xE5, 0x27, 0xE7, 0xE6, 0x26,
    0x22, 0xE2, 0xE3, 0x23, 0xE1, 0x21, 0x20, 0xE0, 0xA0, 0x60, 0x61, 0xA1,
    0x63, 0xA3, 0xA2, 0x62, 0x66, 0xA6, 0xA7, 0x67, 0xA5, 0x65, 0x64, 0xA4,
    0x6C, 0xAC, 0xAD, 0x6D, 0xAF, 0x6F, 0x6E, 0xAE, 0xAA, 0x6A, 0x6B, 0xAB, 
    0x69, 0xA9, 0xA8, 0x68, 0x78, 0xB8, 0xB9, 0x79, 0xBB, 0x7B, 0x7A, 0xBA,
    0xBE, 0x7E, 0x7F, 0xBF, 0x7D, 0xBD, 0xBC, 0x7C, 0xB4, 0x74, 0x75, 0xB5,
    0x77, 0xB7, 0xB6, 0x76, 0x72, 0xB2, 0xB3, 0x73, 0xB1, 0x71, 0x70, 0xB0,
    0x50, 0x90, 0x91, 0x51, 0x93, 0x53, 0x52, 0x92, 0x96, 0x56, 0x57, 0x97,
    0x55, 0x95, 0x94, 0x54, 0x9C, 0x5C, 0x5D, 0x9D, 0x5F, 0x9F, 0x9E, 0x5E,
    0x5A, 0x9A, 0x9B, 0x5B, 0x99, 0x59, 0x58, 0x98, 0x88, 0x48, 0x49, 0x89,
    0x4B, 0x8B, 0x8A, 0x4A, 0x4E, 0x8E, 0x8F, 0x4F, 0x8D, 0x4D, 0x4C, 0x8C,
    0x44, 0x84, 0x85, 0x45, 0x87, 0x47, 0x46, 0x86, 0x82, 0x42, 0x43, 0x83,
    0x41, 0x81, 0x80, 0x40
};

uint16_t
usMBCRC16( uint8_t * pucFrame, uint8_t usLen )
{
    uint8_t           ucCRCHi = 0xFF;
    uint8_t           ucCRCLo = 0xFF;
    int             iIndex;

    while( usLen-- )
    {
        iIndex = ucCRCLo ^ *( pucFrame++ );
        ucCRCLo = ( uint8_t )( ucCRCHi ^ aucCRCHi[iIndex] );
        ucCRCHi = aucCRCLo[iIndex];
    }
    return ( uint16_t )( ucCRCHi << 8 | ucCRCLo );
}
//鍐欏崟涓瘎瀛樺櫒锛屽皢鏁版嵁SV鍐欏叆RegAddr瀵勫瓨鍣ㄤ腑
void ProcessBuff(uint8_t Addr,uint16_t RegAddr,uint16_t SV)
{
	uint16_t TempCRC;
	RS485_sentbuff[0]=Addr;\
	RS485_sentbuff[1]=0x06; 
	RS485_sentbuff[2]=(RegAddr>>8)&0xFF;
	RS485_sentbuff[3]=RegAddr&0xFF;
	RS485_sentbuff[4]= (SV >> 8)&0xFF;
	RS485_sentbuff[5]= SV & 0xFF;
	TempCRC = usMBCRC16(&RS485_sentbuff[0],6);
	RS485_sentbuff[6]= TempCRC & 0xFF;
	RS485_sentbuff[7]= (TempCRC >>8)&0xFF;
}

//KI test
/* KI1 -> PA8  KI2 -> PD2  KI3 -> PD3  KI4 -> PD4 */
int KI_Configuration(void)
{
		GPIO_InitTypeDef GPIO_InitStructure;
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA | RCC_AHB1Periph_GPIOD,ENABLE);
       
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_InitStructure.GPIO_Pin = KI1_PIN;
    GPIO_Init(KI1_PORT,&GPIO_InitStructure);
    
    GPIO_InitStructure.GPIO_Pin = KI2_PIN;
    GPIO_Init(KI2_PORT,&GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = KI3_PIN;
    GPIO_Init(KI3_PORT,&GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = KI4_PIN;
    GPIO_Init(KI4_PORT,&GPIO_InitStructure);
    return 0;
}
//获取引脚ki引脚状态
/* KI1 -> PA8  KI2 -> PD2  KI3 -> PD3  KI4 -> PD4 */
u8 GetKI(u8 ki_num)
{
    u8 ret = 0;
    switch(ki_num)
    {
        case KI1:ret = GPIO_ReadInputDataBit(KI1_PORT,KI1_PIN);break;//读取KI1引脚状态
        case KI2:ret = GPIO_ReadInputDataBit(KI2_PORT,KI2_PIN);break;//读取KI2引脚状态
        case KI3:ret = GPIO_ReadInputDataBit(KI3_PORT,KI3_PIN);break;//读取KI3引脚状态
        case KI4:ret = GPIO_ReadInputDataBit(KI4_PORT,KI4_PIN);break;//读取KI4引脚状态
        default:break;
    }
    return ret;
}
/*液压缸电机驱动器485地址
YYGM_ADDR 0x01
YYlen 8
OUT1_PIN  PE10
OUT2_PIN  PE8
OUT3_PIN  PB1
OUT4_PIN  PA6
OUT5_PIN  PE4
OUT6_PIN  PE1
OUT7_PIN  PB6
OUT8_PIN  PD7*/
//配置八个引脚为液压缸电机输出模式
int KO_Config(void)
{
		GPIO_InitTypeDef GPIO_InitStructure;
    
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA | RCC_AHB1Periph_GPIOB| RCC_AHB1Periph_GPIOD| RCC_AHB1Periph_GPIOE, ENABLE);
    
    GPIO_InitStructure.GPIO_Pin = OUT1_PIN;               
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(OUT1_PORT,&GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = OUT2_PIN;
    GPIO_Init(OUT2_PORT,&GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = OUT3_PIN;
    GPIO_Init(OUT3_PORT,&GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = OUT4_PIN;
    GPIO_Init(OUT4_PORT,&GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = OUT5_PIN;
    GPIO_Init(OUT5_PORT,&GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = OUT6_PIN;
    GPIO_Init(OUT6_PORT,&GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = OUT7_PIN;
    GPIO_Init(OUT7_PORT,&GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = OUT8_PIN;
    GPIO_Init(OUT8_PORT,&GPIO_InitStructure);
    
    return 0;
}
/*
当ko_num且data=Bit_RESET同时成立，执行ko_num引脚置0
当ko_num且data=Bit_SET同时成立，执行ko_num引脚置1
*/
void OutPut(u8 ko_num,u8 data)
{
    switch(ko_num)
    {
        case OUT1:(data == Bit_RESET)?GPIO_ResetBits(OUT1_PORT,OUT1_PIN):GPIO_SetBits(OUT1_PORT,OUT1_PIN);break;
        case OUT2:(data == Bit_RESET)?GPIO_ResetBits(OUT2_PORT,OUT2_PIN):GPIO_SetBits(OUT2_PORT,OUT2_PIN);break;
        case OUT3:(data == Bit_RESET)?GPIO_ResetBits(OUT3_PORT,OUT3_PIN):GPIO_SetBits(OUT3_PORT,OUT3_PIN);break;
        case OUT4:(data == Bit_RESET)?GPIO_ResetBits(OUT4_PORT,OUT4_PIN):GPIO_SetBits(OUT4_PORT,OUT4_PIN);break;
        case OUT5:(data == Bit_RESET)?GPIO_ResetBits(OUT5_PORT,OUT5_PIN):GPIO_SetBits(OUT5_PORT,OUT5_PIN);break;
        case OUT6:(data == Bit_RESET)?GPIO_ResetBits(OUT6_PORT,OUT6_PIN):GPIO_SetBits(OUT6_PORT,OUT6_PIN);break;
        case OUT7:(data == Bit_RESET)?GPIO_ResetBits(OUT7_PORT,OUT7_PIN):GPIO_SetBits(OUT7_PORT,OUT7_PIN);break;
        case OUT8:(data == Bit_RESET)?GPIO_ResetBits(OUT8_PORT,OUT8_PIN):GPIO_SetBits(OUT8_PORT,OUT8_PIN);break;
        default:break;
    }
}

//发送速度给液压缸电机驱动器 
void SetYYGMSpd(int16_t pwm)
{  
		//与电机驱动器通信采用RS485通用协议
		ProcessBuff(YYGM_ADDR, NS_REG_SETSPEED,pwm*10);
		//使用串口3发送数据RS485_sentbuff[8]={0x01,0x06,0x00,0x40,0x03,0xE8,0x00,0x00};YYlen 8
		RS485_Motor_Send( RS485_sentbuff, YYlen);
		CMSentState = 0x08;
		//while(CMSentState != CMRecState);
}

//停止床体升降运动   此函数需要根据举升系统修改
//液压电机驱动器引脚置0，将电机驱动速度置0
void StopBedRun(void)
{
    OutPut(OUT1,0);
    OutPut(OUT2,0);
    OutPut(OUT3,0);
    OutPut(OUT4,0);
	OutPut(OUT5,0);         
    OutPut(OUT6,0);
    OutPut(OUT7,0);
    OutPut(OUT8,0);
    SetYYGMSpd(0);
}

//设置床体上升		此函数需要根据举升系统修改速度
void SetBedRise(void)
{ 
    OutPut(OUT3,1);
    OutPut(OUT7,1);
    OutPut(OUT4,1);
    OutPut(OUT8,0);
		//SetYYGMSpd(100);
	SetYYGMSpd(usSRegHoldBuf[BEDUpPWM]);
}

//设置床体下降    此函数需要根据举升系统修改
void SetBedFall(void)
{
    OutPut(OUT3,1);
    OutPut(OUT7,1);  
    OutPut(OUT4,0);
    OutPut(OUT8,1);
		//SetYYGMSpd(100);
	SetYYGMSpd(usSRegHoldBuf[BEDDownPWM]);
}

//设置床体尾低     此函数需要根据举升系统修改
void SetBedTailDown(void)
{
	OutPut(OUT2,1);          //床尾低
    OutPut(OUT6,1);
	OutPut(OUT4,1);
    OutPut(OUT8,0);
		//SetYYGMSpd(100);
	SetYYGMSpd(usSRegHoldBuf[BEDHeadUpPWM]);	
}

//设置床体头低      此函数需要根据举升系统修改
void SetBedHeadDown(void)
{
    OutPut(OUT2,1);
    OutPut(OUT6,1);
    OutPut(OUT4,0);
    OutPut(OUT8,1);
		//SetYYGMSpd(100);
	SetYYGMSpd(usSRegHoldBuf[BEDTailUpPWM]);
}

//设置床体左倾   此函数需要根据举升系统修改
void SetBedLeft(void)
{
    OutPut(OUT1,1);          //床左倾
    OutPut(OUT5,1);
    OutPut(OUT4,0);
    OutPut(OUT8,1);
		//SetYYGMSpd(100);
	SetYYGMSpd(usSRegHoldBuf[BEDLeftLowPWM]);	
}

//设置床体右倾   此函数需要根据举升系统修改
void SetBedRight(void)
{
    OutPut(OUT1,1);          //床右倾
    OutPut(OUT5,1);
    OutPut(OUT4,1);
    OutPut(OUT8,0);
		//SetYYGMSpd(100);
	SetYYGMSpd(usSRegHoldBuf[BEDRightLowPWM]);	
}

void ToggleLED(u8 led_num)
{
    switch(led_num)
    {
        case LED1:
        {
            if(GPIO_ReadOutputDataBit(GPIOA,GPIO_Pin_3))
                GPIO_ResetBits(GPIOA,GPIO_Pin_3);
            else
                GPIO_SetBits(GPIOA,GPIO_Pin_3);
        }break;
        case LED2:
        {
            if(GPIO_ReadOutputDataBit(GPIOC,GPIO_Pin_0))
                GPIO_ResetBits(GPIOC,GPIO_Pin_0);
            else
                GPIO_SetBits(GPIOC,GPIO_Pin_0);
        }break;
        case LED3:
        {
            if(GPIO_ReadOutputDataBit(GPIOE,GPIO_Pin_6))
                GPIO_ResetBits(GPIOE,GPIO_Pin_6);
            else
                GPIO_SetBits(GPIOE,GPIO_Pin_6);
        }break;
        default:break;
    }
}

void OpenLED(u8 led_num)
{
    switch(led_num)
    {
        case LED1:GPIO_ResetBits(GPIOA,GPIO_Pin_3);break;
        case LED2:GPIO_ResetBits(GPIOC,GPIO_Pin_0);break;
        case LED3:GPIO_ResetBits(GPIOE,GPIO_Pin_6);break;
        default:break;
    }
}

void CloseLED(u8 led_num)
{
    switch(led_num)
    {
        case LED1:GPIO_SetBits(GPIOA,GPIO_Pin_3);break;
        case LED2:GPIO_SetBits(GPIOC,GPIO_Pin_0);break;
        case LED3:GPIO_SetBits(GPIOE,GPIO_Pin_6);break;
        default:break;
    }
}

int LED_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA | RCC_AHB1Periph_GPIOC | RCC_AHB1Periph_GPIOE, ENABLE);
    
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_3;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(GPIOA,&GPIO_InitStructure);
    
		GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0;
    GPIO_Init(GPIOC,&GPIO_InitStructure);
    
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6;
    GPIO_Init(GPIOE,&GPIO_InitStructure);
    
    CloseLED(LED1);
    CloseLED(LED2);
    CloseLED(LED3);
    
    return 0;
}


#define ADC_FilterNum 20
#define ADC_ChannelNum 1

__IO u16 ADC_ConvertedValue;  

typedef struct
{
    u16 ADC_RawData[ADC_FilterNum];
    u32 ADC_Sum;
}_ADC;
static _ADC ADC_Data[ADC_ChannelNum];

u16 GetADC(ADC_TypeDef* ADCx)
{
	//软件启动ADC转换
	ADC_SoftwareStartConv(ADC1);
	//ADC_FLAG_EOC是ADC转换成功的标志，如果转换完成返回set
	while(!ADC_GetFlagStatus(ADC1, ADC_FLAG_EOC ));
	// 清除转换结束标志，为下一次转换做准备
	ADC_ClearFlag(ADC1, ADC_FLAG_EOC );
	// 返回转换后的数字值
	return ADC_GetConversionValue(ADC1);
}

//10ms启动一次AD转换   当AD转换完成后进行一次AD平滑滤波计算   把滤波后的数据更新到寄存器中
void ADC_Convert(void)
{
	 u8 i,j;
   s32 temp = 0;
   u16 tempdata = 0,currentbase;
	 ADC_Data[i].ADC_Sum = 0;//i未进行初始化，可能会出现bug
	
	 /* Start ADC1 Software Conversion */
	 /*
	 ADC_FilterNum 20
     ADC_ChannelNum 1
     */
	 for(i=0;i<ADC_ChannelNum;i++)
    {    
      for(j=0;j<ADC_FilterNum;j++)
      {
       ADC_Data[i].ADC_RawData[j] = GetADC(ADC1);
      }
    }
	 for(i=0; i<ADC_FilterNum-1; i++)					
	{
			for(j = i+1; j< ADC_FilterNum ;j++)
			{
				 if( ADC_Data[0].ADC_RawData[j]<  ADC_Data[0].ADC_RawData[i])
				 {
					 tempdata = ADC_Data[0].ADC_RawData[i];
					 ADC_Data[0].ADC_RawData[i] = ADC_Data[0].ADC_RawData[j];
					 ADC_Data[0].ADC_RawData[j] = tempdata;
				 }
		  }
	}	
	 for(i=5; i<ADC_FilterNum-5; i++)						
	 {
		 ADC_Data[0].ADC_Sum += ADC_Data[0].ADC_RawData[i];
	 }
                       
     //把滤波得到的数据打印出来
     temp = (ADC_Data[0].ADC_Sum)/(ADC_FilterNum-10);
	 currentbase = (u16)((temp*0.080566)+0.5)-7;//转换成mm
     usSRegHoldBuf[BEDHeightOriginal] = (currentbase>>8)&0xFF;
	 usSRegHoldBuf[BEDHeightOriginal+1] = currentbase&0xFF;
	 
}
//高度传感器（通过 ADC 采集模拟信号）的初始化配置函数，主要功能是初始化 ADC1 外设和对应引脚，为后续的高度数据采集做准备。
int HeightSensor_Config(void)
{
    ADC_InitTypeDef       ADC_InitStructure;
	ADC_CommonInitTypeDef ADC_CommonInitStructure;
	GPIO_InitTypeDef      GPIO_InitStructure;
		
    for(u8 i=0;i<ADC_ChannelNum;i++)
    {
        ADC_Data[i].ADC_Sum = 0;
        memset(ADC_Data[i].ADC_RawData,0,ADC_FilterNum);
    }
    
	/* 使能外设时钟 */
		RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
		RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC1, ENABLE);
			
		GPIO_InitStructure.GPIO_Pin = GPIO_Pin_4 ;
		GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AN;
		GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL ;
		GPIO_Init(GPIOA, &GPIO_InitStructure);
    
    /****************************************************************************   
	  PCLK2 = HCLK / 2 
	  下面选择的是2分频
	  ADCCLK = PCLK2 /8 = HCLK / 8 = 168 / 8 = 21M
      ADC采样频率： Sampling Time + Conversion Time = 480 + 12 cycles = 492cyc
                    Conversion Time = 21MHz / 492cyc = 42.6ksps.    这里不对  需要重新计算
	*****************************************************************************/
    
	/* ADC Common 配置 ----------------------------------------------------------*/
    ADC_CommonInitStructure.ADC_Mode = ADC_Mode_Independent;
    ADC_CommonInitStructure.ADC_Prescaler = ADC_Prescaler_Div8;
    ADC_CommonInitStructure.ADC_DMAAccessMode = ADC_DMAAccessMode_Disabled;
    ADC_CommonInitStructure.ADC_TwoSamplingDelay = ADC_TwoSamplingDelay_10Cycles;
    ADC_CommonInit(&ADC_CommonInitStructure);

	/* ADC1 regular channel 12 configuration ************************************/
	ADC_StructInit(&ADC_InitStructure);
	ADC_InitStructure.ADC_Resolution = ADC_Resolution_12b;
	ADC_InitStructure.ADC_ScanConvMode = DISABLE;
	ADC_InitStructure.ADC_ContinuousConvMode = DISABLE;
	ADC_InitStructure.ADC_ExternalTrigConvEdge = ADC_ExternalTrigConvEdge_None;
	ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;
	ADC_InitStructure.ADC_NbrOfConversion = 1;
    ADC_Init(ADC1, &ADC_InitStructure); 
 
	ADC_VBATCmd(ENABLE); 
	/* Enable ADC1 **************************************************************/
    ADC_Cmd(ADC1, ENABLE);
		
	ADC_RegularChannelConfig(ADC1, ADC_Channel_4, 1, ADC_SampleTime_144Cycles );

    return 0;
}

uint8_t OLDRUNCMD = 0,OLDZzzGear = 0,OLDFzzGear = 0,OLDPedal = 0,OLDHrest = 0; 
const int16_t MotorFreq[]={0,300,500,700,900,1100,1300,1500,1700,1900};

void BedRunCtrl(void)
{
		uint8_t Emerg,RUNCMD,ZzzGear,FzzGear,Pedal,Hrest;	
		Emerg = usSRegHoldBuf[BEDEmergency];	// 急停指令（0=正常，非0=急停）
		RUNCMD = usSRegHoldBuf[BEDRunControl];	// 床体运行指令（停止/上升/下降等）
		ZzzGear = usSRegHoldBuf[BEDZZZControl];	// ZZZ电机档位（如床头/床尾电机）
		FzzGear = usSRegHoldBuf[BEDFZZControl];	// FZZ电机档位（如倾斜电机）
		Pedal =	usSRegHoldBuf[BEDHeadrestOrder];// 踏板控制指令
		Hrest =	usSRegHoldBuf[BEDPedalOrder];	// 头枕控制指令
	/*
	CMD_BED_STOP = 0,        //床体停止
	CMD_BED_RISE,          //床体上升
	CMD_BED_FALL,          //床体下降
	CMD_BED_HEAD_UP,       //床头升
	CMD_BED_HEAD_LOW,      //床头低
	CMD_BED_LEFT,          //床体左倾
	CMD_BED_RIGHT,         //床体右倾
}_BedDriveMode;*/
		if((Emerg==0)||(GetKI(KI1)==0))
		{
			if(OLDRUNCMD != RUNCMD)//历史指令与新指令需要不同时才会执行
			{
				switch(RUNCMD)
				{
					case CMD_BED_STOP://问题1上发急停，下位机不响应
					{
						StopBedRun();       
					}break;
					case CMD_BED_RISE://床体上升
					{
						SetBedRise();
					}break;	
					case CMD_BED_FALL: //床体下降
					{
						SetBedFall();
					}break;	
					case CMD_BED_HEAD_UP:              //床头升//手动床尾低
					{
						SetBedTailDown();
					}break;
					case CMD_BED_HEAD_LOW:        //床头低 //手动床头低
					{
						SetBedHeadDown();
					}break;
					case CMD_BED_LEFT: //床体左倾
					{
						SetBedLeft();
					}break;
					case CMD_BED_RIGHT:  //床体右倾
					{
						SetBedRight();
					}break;
					default: break;
				}	
				OLDRUNCMD = RUNCMD;
			}
			else if(ZzzGear != OLDZzzGear)
			{
				// 1. 构建Modbus写寄存器帧：地址ZZZ_ADDR，寄存器NS_REG_SETSPEED，值ZzzGear
				ProcessBuff(ZZZ_ADDR, NS_REG_SETSPEED,ZzzGear);
				// 2. 通过RS485发送帧（YYlen是帧长度，需确认是否为8字节，对应Modbus 0x06功能码）
				RS485_Motor_Send( RS485_sentbuff, YYlen);
				// 3. 更新历史档位，记录发送状态
				OLDZzzGear = ZzzGear;
				// 标记ZZZ电机指令已发送（用于状态反馈）
				CMSentState = 0x09;
			}
			else if(FzzGear != OLDFzzGear)
			{
				ProcessBuff(FZZ_ADDR,REG_SETFREQ,MotorFreq[FzzGear]*2);
				RS485_Motor_Send( RS485_sentbuff, YYlen);
				OLDFzzGear = FzzGear;
				CMSentState = 0x0A;
			}
			else if(Pedal != OLDPedal)
			{
				ProcessBuff(PED_ADDR,0x007E,Pedal);
				RS485_Motor_Send( RS485_sentbuff, YYlen);
				OLDPedal = Pedal;
				CMSentState = 0x0B;
			}
			else if(Hrest != OLDHrest)
			{
				ProcessBuff(HRE_ADDR,0x007F,Hrest);
				RS485_Motor_Send( RS485_sentbuff, YYlen);
				OLDHrest = Hrest; 
				CMSentState = 0x0C;
			}			
	  }
		else 
		{
			if(OLDRUNCMD != CMD_BED_STOP) StopBedRun(); 
			else if(OLDZzzGear != 0)
			{
				ProcessBuff(ZZZ_ADDR, NS_REG_SETSPEED,0);
				RS485_Motor_Send( RS485_sentbuff, YYlen);
			}
			else if(OLDFzzGear != 0)
			{
				ProcessBuff(FZZ_ADDR,REG_SETPWM,0);
				RS485_Motor_Send( RS485_sentbuff, YYlen);	
			}
			else if(OLDPedal != 0)
			{
				ProcessBuff(PED_ADDR,0x007E,0);
				RS485_Motor_Send( RS485_sentbuff, YYlen);	
			}
			else if(OLDHrest != 0)
			{
				ProcessBuff(HRE_ADDR,0x007F,0);
				RS485_Motor_Send( RS485_sentbuff, YYlen);
			}			
		}	  
}
