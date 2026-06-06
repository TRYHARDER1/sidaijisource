/***********************************************************************
文件名称：main.C
功    能：板子上的 3个LED轮流闪烁 
实验平台：基于STM32F407VCT6 开发板
库版本  ：V1.2.1 
***********************************************************************/
#include "main.h"	

//程序版本定义
unsigned char version[4]={0xF3,0xEE,0x00,0x01};
unsigned char incou=0;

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
	/*
		系统时钟配置在system_stm32f4xx.c 文件中的SystemInit()函数中实现，复位后直接在启动文件中运行
	*/
	SystemInit();// 系统时钟初始化
	LED_Config(); // LED初始化
	KO_Config(); //输出控制端口初始化 
	KI_Configuration(); //输入端口初始化
	HeightSensor_Config();// ADC高度传感器初始化
	//串口初始化
	USART3_Configuration(9600); // RS485 电机控制
	UART4_Configuration(115200);// 上位机通信      协议写的是57600
//	USART6_Configuration(9600);// 陀螺仪    //串口6陀螺仪程序会卡死中断里面，注释掉以后串口四可以和上位机通信
	TIM2_Configuration();	//定时器配置
	ProgramVersion(); // 版本号写入寄存器
	while (1)
	{
		if(incou == 10)
		{
			ToggleLED(LED1);
			incou=0;
		}
		
		delay(2100000);//延时约为1s
		incou++;
	}
}
