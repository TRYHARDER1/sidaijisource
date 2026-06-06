
#include  "main.h"

//定义当前运行状态
unsigned char CurrentState;
unsigned char SentState=0,RecState=0,ABNormal=0,CMSentState=0;

//定时器2配置
//定时器溢出时间计算方法:Tout=((4999+1)*(8399+1))/Ft = 1s
//Ft=定时器工作频率,单位:Mhz

void TIM2_Configuration(void)
{
	TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure;
	NVIC_InitTypeDef NVIC_InitStructure;
	
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2,ENABLE);  ///使能TIM2时钟
	
	TIM_TimeBaseInitStructure.TIM_Period = 49999; 	//自动重装载值
	TIM_TimeBaseInitStructure.TIM_Prescaler = 83;  //定时器分频
	TIM_TimeBaseInitStructure.TIM_CounterMode=TIM_CounterMode_Up; //向上计数模式
	TIM_TimeBaseInitStructure.TIM_ClockDivision=TIM_CKD_DIV1; 
	
	TIM_TimeBaseInit(TIM2,&TIM_TimeBaseInitStructure);//初始化TIM2
	
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
	NVIC_InitStructure.NVIC_IRQChannel = TIM2_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_Init(&NVIC_InitStructure);
	
	TIM_ITConfig(TIM2,TIM_IT_Update,ENABLE); //允许定时器2更新中断
	TIM_Cmd(TIM2,ENABLE); //使能定时器2
}

#define NS_REG_KEYSTATE 0x20

static uint8_t lastlastkey=0,lastkey=0,curkey=0;
static uint8_t keystatus=0;
uint8_t keydata = 0;
//读取按键开关状态
void GetKeyStatus(void)
{
    uint16_t temp = 0;
    // 从保持寄存器读取的16位状态（高8位+低8位拼接）
	temp = ((usSRegHoldBuf[ArmDragKEYSTATE]<<8)|usSRegHoldBuf[ArmDragKEYSTATE+1]);
      
    lastlastkey = lastkey;
    lastkey = curkey;
    curkey = temp;

    switch (keystatus)
    {
       case 0:     
       {
          if((lastlastkey == 0) && (lastkey == 1) && (curkey == 1))
          {
             keystatus = 1;
                    
          }
       }break;
       case 1:   
       {
          if((lastlastkey == 1) && (lastkey == 1) && (curkey == 1))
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
3、当前床体角度 由串口中断计算
4、当前床体实时位置原始数据(AD采样得到的值,已经在AD采集函数中实现)
5、当前床体实时位置真实值(经过计算后的值，距离地面的高度)
*/
// 轮询查询电机状态：液压、主振子、副振子、按键...
static unsigned char counter = 0;

void GetDriverRTInfo(void)
{
	eMBMasterReqErrCode err;
	
	if(CMSentState == 0)
	{
		switch(counter)
		{
			case 0:				
			{
				//YYGM_ADDR电机驱动器的地址0x01，查询实时PWM
				err = ReqReadHoldingRegister( YYGM_ADDR,NS_REG_PWMSTA,1 );  
				SentState = 1;
				if(err == MB_MRE_NO_ERR)
				{
					// 请求发送成功：清除链路错误标志（第0位设为0）
					usSRegHoldBuf[BEDMachineLink+1] &= ~(1<<0);
				}
				else
				{
					// 请求发送失败：链路错误标志（第0位设为1）
					usSRegHoldBuf[BEDMachineLink+1] |= 1<<0;
				}
			}break;
			case 1:				
			{
				err = ReqReadHoldingRegister( YYGM_ADDR,NS_REG_AMPSTA,1 );     //查询实时电流
				SentState = 2;
				if(err == MB_MRE_NO_ERR)
				{
					usSRegHoldBuf[BEDMachineLink+1] &= ~(1<<1);
				}
				else
				{
					usSRegHoldBuf[BEDMachineLink+1] |= 1<<1;
				}			
			}break;
			case 2:				
			{
				err = ReqReadHoldingRegister( FZZ_ADDR,REG_SPD,1 );     //查询实时速度
				SentState = 3;
				if(err == MB_MRE_NO_ERR)
				{
					usSRegHoldBuf[BEDMachineLink+1] &= ~(1<<2);
				}
				else
				{
					usSRegHoldBuf[BEDMachineLink+1] |= 1<<2;
				}	
			}break;
			case 3:				
			{
				err = ReqReadHoldingRegister( FZZ_ADDR,REG_AMPSTA,1 );     //查询实时电流
				SentState = 4;
				if(err == MB_MRE_NO_ERR)
				{
					usSRegHoldBuf[BEDMachineLink+1] &= ~(1<<3);
				}
				else
				{
					usSRegHoldBuf[BEDMachineLink+1] |= 1<<3;
				}
			}break;
			case 4:				
			{
				err = ReqReadHoldingRegister( FZZ_ADDR,REG_ERRSTA,1 );     //查询错误报警信息
				SentState = 5;
				if(err == MB_MRE_NO_ERR)
				{
					usSRegHoldBuf[BEDMachineLink+1] &= ~(1<<4);
				}
				else
				{
					usSRegHoldBuf[BEDMachineLink+1] |= 1<<4;
				}
			}break;
			case 5:				
			{
				err = ReqReadHoldingRegister( ZZZ_ADDR,NS_REG_SETSPEED,1 );     //查询实时速度
				SentState = 6;
				if(err == MB_MRE_NO_ERR)
				{
					usSRegHoldBuf[BEDMachineLink+1] &= ~(1<<5);
				}
				else
				{
					usSRegHoldBuf[BEDMachineLink+1] |= 1<<5;
				}
			}break;  
			case 6:				
			{
				err = ReqReadHoldingRegister( ZZZ_ADDR,NS_REG_KEYSTATE,1 );     //查询按键状态
				SentState = 7;
				if(err == MB_MRE_NO_ERR)
				{
					usSRegHoldBuf[BEDMachineLink+1] &= ~(1<<6);
				}
				else
				{
					usSRegHoldBuf[BEDMachineLink+1] |= 1<<6;
				}		
			}break;  
			default:break;		
		}
		if(counter < 6) counter++;
		else counter = 0;	
	}	
  GetKeyStatus();//获取键值的意义？
}

unsigned char GPCount = 0,MoFlag = 0;


//定时器2中断函数
//每隔	time（50ms）中断一次
void TIM2_IRQHandler(void)
{	
	if(TIM_GetITStatus(TIM2,TIM_IT_Update) != RESET) 
	{
		TIM_ClearITPendingBit(TIM2,TIM_FLAG_Update);//清除定时器更新中断标志位,告知系统定时器更新中断已被处理
		// AD高度采集
		ADC_Convert();//启动一次AD转换   当AD转换完成后进行一次AD平滑滤波计算   把滤波后的数据更新到寄存器中
		rs485_receive_data();//读取通信数据// 485接收解析
		BedRunCtrl();			//控制运动// 床体运动控制
		GetDriverRTInfo();		//查询状态信息// 电机状态轮询查询
		
	}	
}

