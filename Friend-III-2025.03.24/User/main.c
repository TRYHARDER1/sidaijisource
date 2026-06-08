/***********************************************************************
文件名称：main.C
功    能：板子上的 3个LED轮流闪烁 
实验平台：基于STM32F407VCT6 开发板
库版本  ：V1.2.1 
***********************************************************************/
#include "main.h"	

//程序版本定义
unsigned char version[4]={0xF3,0xEE,0x00,0x01};

// 把版本写入共享寄存器供上位机读取
void ProgramVersion(void)
{
	usSRegHoldBuf[ProgramVersion0] = version[0];
	usSRegHoldBuf[ProgramVersion0 + 1] = version[1];
	usSRegHoldBuf[ProgramVersion1] = version[2];
	usSRegHoldBuf[ProgramVersion1 + 1] = version[3];
}

/*******************************************************************************
* 函 数 名         : delay
* 函数功能		   : 延时函数，delay(6000000)延时约1s
* 输    入         : i
* 输    出         : 无
*******************************************************************************/
void delay(u32 i)	  
{
	while(i--);
}

int main(void)
{
	uint32_t lastHeartbeatTick = 0;
	SystemInit();
	LED_Config();
	KO_Config();
	KI_Configuration();
	HeightSensor_Config();
	USART3_Configuration(9600);
	UART4_Configuration(115200);
	USART6_Configuration(9600);
	TIM2_Configuration();
	ProgramVersion();
	while (1)
	{
		while(gControlTaskPending != 0U)
		{
			gControlTaskPending--;
			BedRunCtrl();
		}

		/* FIX: 50ms周期任务移出定时器中断，避免在ISR里阻塞串口和ADC处理。 */
		if(gPeriodicTaskPending != 0U)
		{
			gPeriodicTaskPending--;
			ADC_Convert();
			rs485_receive_data();
			BedRunCtrl();
			GetDriverRTInfo();

			if((gPeriodicTaskTicks50ms - lastHeartbeatTick) >= 20U)
			{
				ToggleLED(LED1);
				lastHeartbeatTick = gPeriodicTaskTicks50ms;
			}
		}
	}
}
