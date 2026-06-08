/*********************************************************************
 * 鏂囦欢鍚? 锛歭ed.c
 * 鎻忚堪    锛歭ed 搴旂敤鍑芥暟搴?
 *          
 * 瀹為獙骞冲彴锛氬熀浜嶴TM32F107VCT6 寮€鍙戞澘
 * 纭欢杩炴帴锛?----------------
 *          |   PE13 - LED1   |
 *          |   PE14 - LED2   |
 *          |   PE15 - LED3   |
 *           ----------------- 
 * 搴撶増鏈? 锛歏1.2.1 		
***********************************************************************/
#include "main.h"

/***************  閰嶇疆娑插帇鎺у埗鐢ㄥ埌鐨処/O鍙?*******************/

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


/* 楂樹綅瀛楄妭鐨凜RC 鍊?/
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

/* 浣庝綅瀛楄妭鐨凜RC 鍊?/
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

extern uint8_t OLDZzzGear, OLDFzzGear, OLDPedal, OLDHrest;
//閸愭瑥宕熸稉顏勭槑鐎涙ê娅掗敍灞界殺閺佺増宓丼V閸愭瑥鍙哛egAddr鐎靛嫬鐡ㄩ崳銊よ厬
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
//鑾峰彇寮曡剼ki寮曡剼鐘舵€?
/* KI1 -> PA8  KI2 -> PD2  KI3 -> PD3  KI4 -> PD4 */
u8 GetKI(u8 ki_num)
{
    u8 ret = 0;
    switch(ki_num)
    {
        case KI1:ret = GPIO_ReadInputDataBit(KI1_PORT,KI1_PIN);break;//璇诲彇KI1寮曡剼鐘舵€?
        case KI2:ret = GPIO_ReadInputDataBit(KI2_PORT,KI2_PIN);break;//璇诲彇KI2寮曡剼鐘舵€?
        case KI3:ret = GPIO_ReadInputDataBit(KI3_PORT,KI3_PIN);break;//璇诲彇KI3寮曡剼鐘舵€?
        case KI4:ret = GPIO_ReadInputDataBit(KI4_PORT,KI4_PIN);break;//璇诲彇KI4寮曡剼鐘舵€?
        default:break;
    }
    return ret;
}
/*娑插帇缂哥數鏈洪┍鍔ㄥ櫒485鍦板潃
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
//閰嶇疆鍏釜寮曡剼涓烘恫鍘嬬几鐢垫満杈撳嚭妯″紡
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
褰搆o_num涓攄ata=Bit_RESET鍚屾椂鎴愮珛锛屾墽琛宬o_num寮曡剼缃?
褰搆o_num涓攄ata=Bit_SET鍚屾椂鎴愮珛锛屾墽琛宬o_num寮曡剼缃?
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

//鍙戦€侀€熷害缁欐恫鍘嬬几鐢垫満椹卞姩鍣?
void SetYYGMSpd(int16_t pwm)
{  
		//涓庣數鏈洪┍鍔ㄥ櫒閫氫俊閲囩敤RS485閫氱敤鍗忚
		ProcessBuff(YYGM_ADDR, NS_REG_SETSPEED,pwm*10);
		//浣跨敤涓插彛3鍙戦€佹暟鎹甊S485_sentbuff[8]={0x01,0x06,0x00,0x40,0x03,0xE8,0x00,0x00};YYlen 8
		CancelPendingRs485Read();
		RS485_Motor_Send( RS485_sentbuff, YYlen);
		CMSentState = 0x08;
		//while(CMSentState != CMRecState);
}

static void ClearAllMotionRegisters(void)
{
	usSRegHoldBuf[BEDRunControl] = CMD_BED_STOP;
	usSRegHoldBuf[BEDZZZControl] = 0U;
	usSRegHoldBuf[BEDFZZControl] = 0U;
	usSRegHoldBuf[BEDPedalOrder] = 0U;
	usSRegHoldBuf[BEDHeadrestOrder] = 0U;
}

static void SafeStopAllMotion(void)
{
	ClearAllMotionRegisters();

	if(OLDRUNCMD != CMD_BED_STOP)
	{
		StopBedRun();
		OLDRUNCMD = CMD_BED_STOP;
		return;
	}

	if(OLDZzzGear != 0U)
	{
		ProcessBuff(ZZZ_ADDR, NS_REG_SETSPEED, 0);
		CancelPendingRs485Read();
		RS485_Motor_Send(RS485_sentbuff, YYlen);
		OLDZzzGear = 0U;
		CMSentState = 0x09;
		return;
	}

	if(OLDFzzGear != 0U)
	{
		ProcessBuff(FZZ_ADDR, REG_SETFREQ, 0);
		CancelPendingRs485Read();
		RS485_Motor_Send(RS485_sentbuff, YYlen);
		OLDFzzGear = 0U;
		CMSentState = 0x0A;
		return;
	}

	if(OLDPedal != 0U)
	{
		ProcessBuff(PED_ADDR, 0x007E, 0);
		CancelPendingRs485Read();
		RS485_Motor_Send(RS485_sentbuff, YYlen);
		OLDPedal = 0U;
		CMSentState = 0x0B;
		return;
	}

	if(OLDHrest != 0U)
	{
		ProcessBuff(HRE_ADDR, 0x007F, 0);
		CancelPendingRs485Read();
		RS485_Motor_Send(RS485_sentbuff, YYlen);
		OLDHrest = 0U;
		CMSentState = 0x0C;
	}
}

//鍋滄搴婁綋鍗囬檷杩愬姩   姝ゅ嚱鏁伴渶瑕佹牴鎹妇鍗囩郴缁熶慨鏀?
//娑插帇鐢垫満椹卞姩鍣ㄥ紩鑴氱疆0锛屽皢鐢垫満椹卞姩閫熷害缃?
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

//璁剧疆搴婁綋涓婂崌		姝ゅ嚱鏁伴渶瑕佹牴鎹妇鍗囩郴缁熶慨鏀归€熷害
void SetBedRise(void)
{ 
    OutPut(OUT3,1);
    OutPut(OUT7,1);
    OutPut(OUT4,1);
    OutPut(OUT8,0);
		//SetYYGMSpd(100);
	SetYYGMSpd(usSRegHoldBuf[BEDUpPWM]);
}

//璁剧疆搴婁綋涓嬮檷    姝ゅ嚱鏁伴渶瑕佹牴鎹妇鍗囩郴缁熶慨鏀?
void SetBedFall(void)
{
    OutPut(OUT3,1);
    OutPut(OUT7,1);  
    OutPut(OUT4,0);
    OutPut(OUT8,1);
		//SetYYGMSpd(100);
	SetYYGMSpd(usSRegHoldBuf[BEDDownPWM]);
}

//璁剧疆搴婁綋灏句綆     姝ゅ嚱鏁伴渶瑕佹牴鎹妇鍗囩郴缁熶慨鏀?
void SetBedTailDown(void)
{
	OutPut(OUT2,1);          //搴婂熬浣?
    OutPut(OUT6,1);
	OutPut(OUT4,1);
    OutPut(OUT8,0);
		//SetYYGMSpd(100);
	SetYYGMSpd(usSRegHoldBuf[BEDHeadUpPWM]);	
}

//璁剧疆搴婁綋澶翠綆      姝ゅ嚱鏁伴渶瑕佹牴鎹妇鍗囩郴缁熶慨鏀?
void SetBedHeadDown(void)
{
    OutPut(OUT2,1);
    OutPut(OUT6,1);
    OutPut(OUT4,0);
    OutPut(OUT8,1);
		//SetYYGMSpd(100);
	SetYYGMSpd(usSRegHoldBuf[BEDTailUpPWM]);
}

//璁剧疆搴婁綋宸﹀€?  姝ゅ嚱鏁伴渶瑕佹牴鎹妇鍗囩郴缁熶慨鏀?
void SetBedLeft(void)
{
    OutPut(OUT1,1);          //搴婂乏鍊?
    OutPut(OUT5,1);
    OutPut(OUT4,0);
    OutPut(OUT8,1);
		//SetYYGMSpd(100);
	SetYYGMSpd(usSRegHoldBuf[BEDLeftLowPWM]);	
}

//璁剧疆搴婁綋鍙冲€?  姝ゅ嚱鏁伴渶瑕佹牴鎹妇鍗囩郴缁熶慨鏀?
void SetBedRight(void)
{
    OutPut(OUT1,1);          //搴婂彸鍊?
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
	//杞欢鍚姩ADC杞崲
	ADC_SoftwareStartConv(ADC1);
	//ADC_FLAG_EOC鏄疉DC杞崲鎴愬姛鐨勬爣蹇楋紝濡傛灉杞崲瀹屾垚杩斿洖set
	while(!ADC_GetFlagStatus(ADC1, ADC_FLAG_EOC ));
	// 娓呴櫎杞崲缁撴潫鏍囧織锛屼负涓嬩竴娆¤浆鎹㈠仛鍑嗗
	ADC_ClearFlag(ADC1, ADC_FLAG_EOC );
	// 杩斿洖杞崲鍚庣殑鏁板瓧鍊?
	return ADC_GetConversionValue(ADC1);
}

//10ms鍚姩涓€娆D杞崲   褰揂D杞崲瀹屾垚鍚庤繘琛屼竴娆D骞虫粦婊ゆ尝璁＄畻   鎶婃护娉㈠悗鐨勬暟鎹洿鏂板埌瀵勫瓨鍣ㄤ腑
void ADC_Convert(void)
{
	 u8 i,j;
   s32 temp = 0;
   s32 currentbase = 0;
   u16 tempdata = 0;
	
	 /* Start ADC1 Software Conversion */
	 /*
	 ADC_FilterNum 20
     ADC_ChannelNum 1
     */
	 for(i=0;i<ADC_ChannelNum;i++)
    {    
      /* FIX: 姣忎釜閫氶亾杩涘叆閲囨牱鍓嶅厛鍒濆鍖栫疮璁″€硷紝閬垮厤鏈垵濮嬪寲绱㈠紩瓒婄晫銆?*/
      ADC_Data[i].ADC_Sum = 0;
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
                       
     //鎶婃护娉㈠緱鍒扮殑鏁版嵁鎵撳嵃鍑烘潵
     temp = (ADC_Data[0].ADC_Sum)/(ADC_FilterNum-10);
	 currentbase = (s32)((temp*0.080566)+0.5) - 7;//杞崲鎴恗m
   if(currentbase < 0)
   {
     currentbase = 0;
   }
     usSRegHoldBuf[BEDHeightOriginal] = (currentbase>>8)&0xFF;
	 usSRegHoldBuf[BEDHeightOriginal+1] = currentbase&0xFF;
	 
}
//楂樺害浼犳劅鍣紙閫氳繃 ADC 閲囬泦妯℃嫙淇″彿锛夌殑鍒濆鍖栭厤缃嚱鏁帮紝涓昏鍔熻兘鏄垵濮嬪寲 ADC1 澶栬鍜屽搴斿紩鑴氾紝涓哄悗缁殑楂樺害鏁版嵁閲囬泦鍋氬噯澶囥€?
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
    
	/* 浣胯兘澶栬鏃堕挓 */
		RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
		RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC1, ENABLE);
			
		GPIO_InitStructure.GPIO_Pin = GPIO_Pin_4 ;
		GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AN;
		GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL ;
		GPIO_Init(GPIOA, &GPIO_InitStructure);
    
    /****************************************************************************   
	  PCLK2 = HCLK / 2 
	  涓嬮潰閫夋嫨鐨勬槸2鍒嗛
	  ADCCLK = PCLK2 /8 = HCLK / 8 = 168 / 8 = 21M
      ADC閲囨牱棰戠巼锛?Sampling Time + Conversion Time = 480 + 12 cycles = 492cyc
                    Conversion Time = 21MHz / 492cyc = 42.6ksps.    杩欓噷涓嶅  闇€瑕侀噸鏂拌绠?
	*****************************************************************************/
    
	/* ADC Common 閰嶇疆 ----------------------------------------------------------*/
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
#define FZZ_GEAR_LEVELS ((uint8_t)(sizeof(MotorFreq) / sizeof(MotorFreq[0])))

void BedRunCtrl(void)
{
	uint8_t Emerg,RUNCMD,ZzzGear,FzzGear,Pedal,Hrest,HardwareSafe;

	Emerg = usSRegHoldBuf[BEDEmergency];
	RUNCMD = usSRegHoldBuf[BEDRunControl];
	ZzzGear = usSRegHoldBuf[BEDZZZControl];
	FzzGear = usSRegHoldBuf[BEDFZZControl];
	/* FIX: 韪忔澘/澶存灂瀵勫瓨鍣ㄦ槧灏勭籂姝ｃ€?*/
	Pedal = usSRegHoldBuf[BEDPedalOrder];
	Hrest = usSRegHoldBuf[BEDHeadrestOrder];
	HardwareSafe = (GetKI(KI1) == 0U);
	/*
	CMD_BED_STOP = 0,        //搴婁綋鍋滄
	CMD_BED_RISE,          //搴婁綋涓婂崌
	CMD_BED_FALL,          //搴婁綋涓嬮檷
	CMD_BED_HEAD_UP,       //搴婂ご鍗?
	CMD_BED_HEAD_LOW,      //搴婂ご浣?
	CMD_BED_LEFT,          //搴婁綋宸﹀€?
	CMD_BED_RIGHT,         //搴婁綋鍙冲€?
}_BedDriveMode;*/
	/* FIX: 杞欢鎬ュ仠銆侀€氫俊閾捐矾鍜岀‖浠跺畨鍏ㄩ摼閮芥甯告椂锛屾墠鍏佽杩愬姩銆?*/
	if((Emerg == 0U) && HardwareSafe && (gUpperCommLost == 0U))
		{
			if(OLDRUNCMD != RUNCMD)//鍘嗗彶鎸囦护涓庢柊鎸囦护闇€瑕佷笉鍚屾椂鎵嶄細鎵ц
			{
				switch(RUNCMD)
				{
					case CMD_BED_STOP://闂1涓婂彂鎬ュ仠锛屼笅浣嶆満涓嶅搷搴?
					{
						StopBedRun();       
					}break;
					case CMD_BED_RISE://搴婁綋涓婂崌
					{
						SetBedRise();
					}break;	
					case CMD_BED_FALL: //搴婁綋涓嬮檷
					{
						SetBedFall();
					}break;	
					case CMD_BED_HEAD_UP:              //搴婂ご鍗?/鎵嬪姩搴婂熬浣?
					{
						SetBedTailDown();
					}break;
					case CMD_BED_HEAD_LOW:        //搴婂ご浣?//鎵嬪姩搴婂ご浣?
					{
						SetBedHeadDown();
					}break;
					case CMD_BED_LEFT: //搴婁綋宸﹀€?
					{
						SetBedLeft();
					}break;
					case CMD_BED_RIGHT:  //搴婁綋鍙冲€?
					{
						SetBedRight();
					}break;
					default: break;
				}	
				OLDRUNCMD = RUNCMD;
			}
			else if(ZzzGear != OLDZzzGear)
			{
				// 1. 鏋勫缓Modbus鍐欏瘎瀛樺櫒甯э細鍦板潃ZZZ_ADDR锛屽瘎瀛樺櫒NS_REG_SETSPEED锛屽€糧zzGear
				ProcessBuff(ZZZ_ADDR, NS_REG_SETSPEED,ZzzGear);
				// 2. 閫氳繃RS485鍙戦€佸抚锛圷Ylen鏄抚闀垮害锛岄渶纭鏄惁涓?瀛楄妭锛屽搴擬odbus 0x06鍔熻兘鐮侊級
				CancelPendingRs485Read();
				RS485_Motor_Send( RS485_sentbuff, YYlen);
				// 3. 鏇存柊鍘嗗彶妗ｄ綅锛岃褰曞彂閫佺姸鎬?
				OLDZzzGear = ZzzGear;
				// 鏍囪ZZZ鐢垫満鎸囦护宸插彂閫侊紙鐢ㄤ簬鐘舵€佸弽棣堬級
				CMSentState = 0x09;
			}
			else if(FzzGear != OLDFzzGear)
			{
				if(FzzGear >= FZZ_GEAR_LEVELS)
				{
					FzzGear = 0U;
					usSRegHoldBuf[BEDFZZControl] = 0U;
				}
				ProcessBuff(FZZ_ADDR,REG_SETFREQ,MotorFreq[FzzGear]*2);
				CancelPendingRs485Read();
				RS485_Motor_Send( RS485_sentbuff, YYlen);
				OLDFzzGear = FzzGear;
				CMSentState = 0x0A;
			}
			else if(Pedal != OLDPedal)
			{
				ProcessBuff(PED_ADDR,0x007E,Pedal);
				CancelPendingRs485Read();
				RS485_Motor_Send( RS485_sentbuff, YYlen);
				OLDPedal = Pedal;
				CMSentState = 0x0B;
			}
			else if(Hrest != OLDHrest)
			{
				ProcessBuff(HRE_ADDR,0x007F,Hrest);
				CancelPendingRs485Read();
				RS485_Motor_Send( RS485_sentbuff, YYlen);
				OLDHrest = Hrest; 
				CMSentState = 0x0C;
			}			
	  }
		else 
		{
			/* FIX: 鎬ュ仠/閫氫俊涓㈠け鏃剁敱涓嬩綅鏈轰富鍔ㄥ畬鎴愬叏閾捐矾鍋滄満銆?*/
			SafeStopAllMotion();
		}	  
}
