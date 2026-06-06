#ifndef _LED_H_
#define _LED_H_


//液压缸电机驱动器485地址
#define YYGM_ADDR 0x01
#define YYlen 8

#define OUT1_PORT GPIOE
#define OUT1_PIN  GPIO_Pin_10
#define OUT2_PORT GPIOE
#define OUT2_PIN  GPIO_Pin_8
#define OUT3_PORT GPIOB
#define OUT3_PIN  GPIO_Pin_1
#define OUT4_PORT GPIOA
#define OUT4_PIN  GPIO_Pin_6
#define OUT5_PORT GPIOE
#define OUT5_PIN  GPIO_Pin_4
#define OUT6_PORT GPIOE
#define OUT6_PIN  GPIO_Pin_1
#define OUT7_PORT GPIOB
#define OUT7_PIN  GPIO_Pin_6
#define OUT8_PORT GPIOD
#define OUT8_PIN  GPIO_Pin_7

typedef enum
{
	CMD_BED_STOP = 0,        //床体停止
	CMD_BED_RISE,          //床体上升
	CMD_BED_FALL,          //床体下降
	CMD_BED_HEAD_UP,       //床头升
	CMD_BED_HEAD_LOW,      //床头低
	CMD_BED_LEFT,          //床体左倾
	CMD_BED_RIGHT,         //床体右倾
}_BedDriveMode;

extern __IO u16 ADC_ConvertedValue;	

extern uint8_t OLDRUNCMD;
extern uint16_t usMBCRC16( uint8_t * pucFrame, uint8_t usLen );
extern void SetYYGMSpd(int16_t pwm);
//LED
enum{LED1=1,LED2,LED3};
extern int LED_Config(void);
extern void ToggleLED(u8 led_num);

extern void ProcessBuff(uint8_t Addr,uint16_t RegAddr,uint16_t SV);
//KI
enum {KI1,KI2,KI3,KI4};
extern int KI_Configuration(void);
extern u8 GetKI(u8 ki_num);

//KO
enum{OUT1,OUT2,OUT3,OUT4,OUT5,OUT6,OUT7,OUT8};
extern int KO_Config(void);
extern void OutPut(u8 ko_num,u8 data);

extern void StopBedRun(void);
extern void SetBedRise(void);
extern void SetBedFall(void);
extern void SetBedTailDown(void);
extern void SetBedHeadDown(void);
extern void SetBedLeft(void);
extern void SetBedRight(void);

extern void ADC_Convert(void);
extern int HeightSensor_Config(void);
extern void BedRunCtrl(void);
#endif
