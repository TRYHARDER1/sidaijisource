
#include  "main.h"

unsigned char CurrentState;
unsigned char SentState=0,RecState=0,ABNormal=0,CMSentState=0;
volatile uint8_t gPeriodicTaskPending = 0;
volatile uint8_t gControlTaskPending = 0;
volatile uint8_t gUpperCommValid = 0;
volatile uint8_t gUpperCommLost = 0;
volatile uint8_t gRs485WriteTimeout = 0;
volatile uint8_t gPendingRs485ReadState = 0;
volatile uint8_t gUart6Enabled = 0;
volatile uint8_t gUart6Online = 0;
volatile uint32_t gPeriodicTaskTicks50ms = 0;
volatile uint32_t gLastUpperFrameTick = 0;
volatile uint32_t gLastRs485WriteTick = 0;
volatile uint32_t gLastRs485ReadTick = 0;
volatile uint32_t gLastUart6FrameTick = 0;

//定时�?配置
//定时器溢出时间计算方�?Tout=((4999+1)*(8399+1))/Ft = 1s
//Ft=定时器工作频�?单位:Mhz

void TIM2_Configuration(void)
{
	TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure;
	NVIC_InitTypeDef NVIC_InitStructure;
	
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2,ENABLE);  ///使能TIM2时钟
	
	TIM_TimeBaseInitStructure.TIM_Period = 49999; 	//自动重装载�?
	TIM_TimeBaseInitStructure.TIM_Prescaler = 83;  //定时器分�?
	TIM_TimeBaseInitStructure.TIM_CounterMode=TIM_CounterMode_Up; //向上计数模式
	TIM_TimeBaseInitStructure.TIM_ClockDivision=TIM_CKD_DIV1; 
	
	TIM_TimeBaseInit(TIM2,&TIM_TimeBaseInitStructure);//初始化TIM2
	
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
	NVIC_InitStructure.NVIC_IRQChannel = TIM2_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_Init(&NVIC_InitStructure);
	
	TIM_ITConfig(TIM2,TIM_IT_Update,ENABLE); //允许定时�?更新中断
	TIM_Cmd(TIM2,ENABLE); //使能定时�?
}

#define NS_REG_KEYSTATE 0x20
#define KEY_STATE_ACTIVE              0x00FFU
#define UPPER_COMM_TIMEOUT_TICKS      20U
#define RS485_WRITE_TIMEOUT_TICKS      6U
#define UART6_TIMEOUT_TICKS           40U
#define LOWER_ERR_DOWNSTREAM_LINK     0x01U
#define LOWER_ERR_UPPER_COMM_LOST     0x02U
#define LOWER_ERR_RS485_EXCEPTION     0x04U
#define LOWER_ERR_UART6_ABNORMAL      0x08U
#define LOWER_ERR_DRIVER_ALARM        0x10U
#define LOWER_ERR_RS485_TIMEOUT       0x20U

static uint16_t lastlastkey=0,lastkey=0,curkey=0;
static uint8_t keystatus=0;
uint8_t keydata = 0;

static void RequestFastControl(uint8_t passCount)
{
	if(gControlTaskPending < passCount)
	{
		gControlTaskPending = passCount;
	}
}

static uint8_t IsMotionCommandActive(void)
{
	if((usSRegHoldBuf[BEDRunControl] != CMD_BED_STOP) ||
	   (usSRegHoldBuf[BEDZZZControl] != 0U) ||
	   (usSRegHoldBuf[BEDFZZControl] != 0U) ||
	   (usSRegHoldBuf[BEDPedalOrder] != 0U) ||
	   (usSRegHoldBuf[BEDHeadrestOrder] != 0U))
	{
		return TRUE;
	}

	return FALSE;
}

static void UpdateErrorRegisters(void)
{
	uint8_t errCode = 0;
	uint8_t hardwareState = 0;

	if(usSRegHoldBuf[BEDMachineLink + 1] != 0U)
	{
		errCode |= LOWER_ERR_DOWNSTREAM_LINK;
	}
	if(gUpperCommLost != 0U)
	{
		errCode |= LOWER_ERR_UPPER_COMM_LOST;
	}
	if(ABNormal != 0U)
	{
		errCode |= LOWER_ERR_RS485_EXCEPTION;
	}
	if(gRs485WriteTimeout != 0U)
	{
		errCode |= LOWER_ERR_RS485_TIMEOUT;
	}
	if((gUart6Enabled != 0U) && (gUart6Online == 0U))
	{
		errCode |= LOWER_ERR_UART6_ABNORMAL;
	}
	if((usSRegHoldBuf[BEDFZZErrAlarm] != 0U) || (usSRegHoldBuf[BEDFZZErrAlarm + 1] != 0U))
	{
		errCode |= LOWER_ERR_DRIVER_ALARM;
	}

	if(GetKI(KI1) != 0U) hardwareState |= 1U << 0;
	if(GetKI(KI2) != 0U) hardwareState |= 1U << 1;
	if(GetKI(KI3) != 0U) hardwareState |= 1U << 2;
	if(GetKI(KI4) != 0U) hardwareState |= 1U << 3;

	usSRegHoldBuf[BEDHydraulicErr] = 0x00;
	usSRegHoldBuf[BEDHydraulicErr + 1] = errCode;
	usSRegHoldBuf[BEDHardwareEmerge] = 0x00;
	usSRegHoldBuf[BEDHardwareEmerge + 1] = hardwareState;
}

static void HandleRuntimeProtection(void)
{
	if((gUpperCommValid != 0U) &&
	   ((gPeriodicTaskTicks50ms - gLastUpperFrameTick) > UPPER_COMM_TIMEOUT_TICKS))
	{
		if(gUpperCommLost == 0U)
		{
			gUpperCommLost = 1;
			if(IsMotionCommandActive() != FALSE)
			{
				RequestFastControl(5U);
			}
		}
	}

	if((CMSentState != 0U) &&
	   ((gPeriodicTaskTicks50ms - gLastRs485WriteTick) > RS485_WRITE_TIMEOUT_TICKS))
	{
		CMSentState = 0U;
		gRs485WriteTimeout = 1U;
		ABNormal = 0x01;
		RS485_ResetChannel();
		if(IsMotionCommandActive() != FALSE)
		{
			RequestFastControl(5U);
		}
	}

	if((gPendingRs485ReadState != 0U) &&
	   ((gPeriodicTaskTicks50ms - gLastRs485ReadTick) > RS485_WRITE_TIMEOUT_TICKS))
	{
		gRs485WriteTimeout = 1U;
		ABNormal = 0x01;
		UpdateDownstreamLinkState(gPendingRs485ReadState, FALSE);
		gPendingRs485ReadState = 0U;
		RS485_ResetChannel();
	}

	if(gUart6Enabled != 0U)
	{
		if((gPeriodicTaskTicks50ms - gLastUart6FrameTick) <= UART6_TIMEOUT_TICKS)
		{
			gUart6Online = 1U;
		}
		else
		{
			gUart6Online = 0U;
		}
	}

	UpdateErrorRegisters();
}
//读取按键开关状�?
void GetKeyStatus(void)
{
    uint16_t temp = 0;
    // 从保持寄存器读取�?6位状态（�?�?�?位拼接）
	temp = ((usSRegHoldBuf[ArmDragKEYSTATE]<<8)|usSRegHoldBuf[ArmDragKEYSTATE+1]);
	if(temp != 0U)
	{
		temp = KEY_STATE_ACTIVE;
	}

	usSRegHoldBuf[BEDHeadPedalState] = (temp >> 8) & 0xFF;
	usSRegHoldBuf[BEDHeadPedalState + 1] = temp & 0xFF;
       
    lastlastkey = lastkey;
    lastkey = curkey;
    curkey = temp;

    switch (keystatus)
    {
       case 0:     
       {
          if((lastlastkey == 0U) && (lastkey == KEY_STATE_ACTIVE) && (curkey == KEY_STATE_ACTIVE))
          {
             keystatus = 1;
                     
          }
       }break;
       case 1:   
       {
          if((lastlastkey == KEY_STATE_ACTIVE) && (lastkey == KEY_STATE_ACTIVE) && (curkey == KEY_STATE_ACTIVE))
          {
             keystatus = 2;
             keydata = KEY_ENABLE_DRAGE;
          }
       }break;
       case 2:
       {
          if((lastlastkey == 0) && (lastkey == 0) && (curkey == 0))
          {
             keystatus = 0;
             keydata = 0;
          }
       }break;
       default:break;
   }    
}

uint8_t KeyGetKey(uint8_t to)
{
    uint8_t ret;
    to = to;
    
    ret = keydata;
    return ret;
}

/* 获取床体控制任务需要的实时信息
1、液压缸电机实时速度
2、液压缸电机实时电流
3、当前床体角�?由串口中断计�?
4、当前床体实时位置原始数�?AD采样得到的�?已经在AD采集函数中实�?
5、当前床体实时位置真实�?经过计算后的值，距离地面的高�?
*/
// 轮询查询电机状态：液压、主振子、副振子、按�?..
static unsigned char counter = 0;

void GetDriverRTInfo(void)
{
    eMBMasterReqErrCode err;
    HandleRuntimeProtection();
    if((CMSentState == 0U) && (gPendingRs485ReadState == 0U))
    {
        switch(counter)
        {
            case 0:
            {
                err = ReqReadHoldingRegister(YYGM_ADDR, NS_REG_PWMSTA, 1);
                SentState = 1;
                if(err == MB_MRE_NO_ERR)
                {
                    gPendingRs485ReadState = SentState;
                    gLastRs485ReadTick = gPeriodicTaskTicks50ms;
                }
                else UpdateDownstreamLinkState(SentState, FALSE);
            }break;
            case 1:
            {
                err = ReqReadHoldingRegister(YYGM_ADDR, NS_REG_AMPSTA, 1);
                SentState = 2;
                if(err == MB_MRE_NO_ERR)
                {
                    gPendingRs485ReadState = SentState;
                    gLastRs485ReadTick = gPeriodicTaskTicks50ms;
                }
                else UpdateDownstreamLinkState(SentState, FALSE);
            }break;
            case 2:
            {
                err = ReqReadHoldingRegister(FZZ_ADDR, REG_SPD, 1);
                SentState = 3;
                if(err == MB_MRE_NO_ERR)
                {
                    gPendingRs485ReadState = SentState;
                    gLastRs485ReadTick = gPeriodicTaskTicks50ms;
                }
                else UpdateDownstreamLinkState(SentState, FALSE);
            }break;
            case 3:
            {
                err = ReqReadHoldingRegister(FZZ_ADDR, REG_AMPSTA, 1);
                SentState = 4;
                if(err == MB_MRE_NO_ERR)
                {
                    gPendingRs485ReadState = SentState;
                    gLastRs485ReadTick = gPeriodicTaskTicks50ms;
                }
                else UpdateDownstreamLinkState(SentState, FALSE);
            }break;
            case 4:
            {
                err = ReqReadHoldingRegister(FZZ_ADDR, REG_ERRSTA, 1);
                SentState = 5;
                if(err == MB_MRE_NO_ERR)
                {
                    gPendingRs485ReadState = SentState;
                    gLastRs485ReadTick = gPeriodicTaskTicks50ms;
                }
                else UpdateDownstreamLinkState(SentState, FALSE);
            }break;
            case 5:
            {
                err = ReqReadHoldingRegister(ZZZ_ADDR, NS_REG_SPDSTA, 1);
                SentState = 6;
                if(err == MB_MRE_NO_ERR)
                {
                    gPendingRs485ReadState = SentState;
                    gLastRs485ReadTick = gPeriodicTaskTicks50ms;
                }
                else UpdateDownstreamLinkState(SentState, FALSE);
            }break;
            case 6:
            {
                err = ReqReadHoldingRegister(ZZZ_ADDR, NS_REG_KEYSTATE, 1);
                SentState = 7;
                if(err == MB_MRE_NO_ERR)
                {
                    gPendingRs485ReadState = SentState;
                    gLastRs485ReadTick = gPeriodicTaskTicks50ms;
                }
                else UpdateDownstreamLinkState(SentState, FALSE);
            }break;
            case 7:
            {
                err = ReqReadHoldingRegister(ZZZ_ADDR, NS_REG_AMPSTA, 1);
                SentState = 0x0D;
                if(err == MB_MRE_NO_ERR)
                {
                    gPendingRs485ReadState = SentState;
                    gLastRs485ReadTick = gPeriodicTaskTicks50ms;
                }
                else UpdateDownstreamLinkState(SentState, FALSE);
            }break;
            default:
                break;
        }
        if(counter < 7U) counter++;
        else counter = 0U;
    }
    GetKeyStatus();
}
unsigned char GPCount = 0,MoFlag = 0;


//定时�?中断函数
//每隔	time�?0ms）中断一�?
void TIM2_IRQHandler(void)
{
    if(TIM_GetITStatus(TIM2,TIM_IT_Update) != RESET)
    {
        /* FIX: keep the ISR short and schedule the real work for main loop. */
        TIM_ClearITPendingBit(TIM2,TIM_IT_Update);
        gPeriodicTaskTicks50ms++;
        if(gPeriodicTaskPending < 0xFFU)
        {
            gPeriodicTaskPending++;
        }
    }
}
