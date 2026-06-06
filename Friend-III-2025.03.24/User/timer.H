#ifndef _TIMER_H_
#define _TIMER_H_

#define KEY_ENABLE_DRAGE		0x05              

//副阵子电机控制通信地址
#define FZZ_ADDR 0x02

//主振子电机控制通信地址
#define ZZZ_ADDR 0x03

//脚踏通信地址
#define PED_ADDR 0x04

//头枕通信地址
#define HRE_ADDR 0x05

//AQMD NS系列MODBUS参数
enum 
{
    // 设备信息(只读)
    NS_REG_DEVID   = 0x00,		// 设备ID
    NS_REG_VERSION = 0x01,		// 版本号
    NS_REG_DEVNAME = 0x02,		// 设备名称
    NS_REG_PWMMAX  = 0x0a,		// 最大PWM数值
    NS_REG_PWMFREQ = 0x0b,		// PWM频率
    NS_REG_ISETMAX = 0x0c,		// 最大电流
    NS_REG_IRS	   = 0x0d,		// 电流分辨率

    // 查询状态命令
    NS_REG_PWMSTA = 0x10,		// 驱动器实时PWM输出，pwm数值存放的寄存器的地址
    NS_REG_AMPSTA = 0x11,		// 电机实时电流 / 10
    NS_REG_SPDSTA = 0x12,		// 电机实时换向频率 * 10	
    NS_REG_IN1VTG = 0x14,		// IN1电压
    NS_REG_IN2VTG = 0x15,		// IN2电压
    NS_REG_DIFVTG = 0x16,		// IN1，IN2差分电压
    NS_REG_SQ1LV  = 0x18,		// SQ1电平
    NS_REG_SQ2LV  = 0x19,		// SQ2电平
    NS_REG_DE     = 0x1A,		// DE电平

    // 调速命令
    NS_REG_SETSPEED  = 0x40,	    // 设置速度 -1000~1000 大于0正转，小于0反转，等于0刹车	
    NS_REG_STOPLOCK  = 0x42,		// 停止并自锁 0~1000
    NS_REG_UNLOCK      = 0x44,		// 自然停止或释放自锁

    // 电位器控制时候设置参数
    NS_REG_AI1DIR     = 0x50,	// AI1端口方向
    NS_REG_AI2DIR     = 0x51,	// AI2端口方向
    NS_REG_AI1VAL     =  0x52,	// AI1端口电平
    NS_REG_AI2VAL     =  0x53,	// AI2端口电平	
    NS_REG_SAVEAI1AI2  =  0x54,    //存储AI1和AI2端口的状态

    // 调速控制参数设置
    NS_REG_ALOWLEV      = 0x70, //模拟信号电压范围下限
    NS_REG_AHIGHLEV     = 0x71, //模拟信号电压范围上限
    NS_REG_CURRENTVALUE 	= 0x72, //自测速自定义电流波动阈值

    // 参数配置 - 调速、运动相关
    NS_REG_SETMODE = 0x80,	 // 调速方式
    NS_REG_STALLSTOPTIME = 0x81,	 // 堵转停止时间
    NS_REG_ENABLESQ = 0x82,	 // 是否使能限位
    NS_REG_SQ1TRIG = 0x83,	// SQ1 限位动作电平，正转限位
    NS_REG_SQ2TRIG = 0x84,	// SQ2 限位动作电平，反转限位
    NS_REG_ACCETIME = 0x85,	// 加速缓冲时间
    NS_REG_AMPRATED = 0x86, // 电机额定电流
    NS_REG_AMPWORK = 0x87, // 电机最大启动/负载电流
    NS_REG_AMPBRAKE = 0x88,	// 电机制动(刹车)电流
    NS_REG_STOPTIME = 0x89,	// 制动缓冲时间

    // 参数配置 - 波特率
    NS_REG_SETBAUDHIGH = 0x8A,	 	// 波特率四字节整型高半字
    NS_REG_SETBAUDLOW = 0X8B,		// 波特率四字节整型低半字
    NS_REG_SETPARITY = 0x8C,			// 串口校验方式
    NS_REG_DISSETTING = 0x8D,		//串口通讯控制方式时是否禁止配置
    NS_REG_TIMEDELAY = 0x8E,		    // 通讯中断停机时间
    NS_REG_DECETIME = 0x8F,         //减速缓冲时间

    // PID参数
    NS_REG_KP_HIGH = 0x90,	// P 系数四字节浮点型高半字
    NS_REG_KP_LOW = 0x91,	// P 系数四字节浮点型低半字
    NS_REG_KI_HIGH = 0x92,	// I 系数四字节浮点型高半字
    NS_REG_KI_LOW = 0x93,	// I 系数四字节浮点型低半字
    NS_REG_KD_HIGH = 0x94,	// D 系数四字节浮点型高半字
    NS_REG_KD_LOW = 0x95,	// D 系数四字节浮点型低半字
    NS_REG_PID_T = 0x97,		// D 调节节拍周期

    // 预设速度方式
    NS_REG_FIXSPD_MODE = 0xA0,		// 工作模式
    NS_REG_FIXSPD_CTRL = 0xA1,		// 触发方式
    NS_REG_FIXSPD_FWD = 0xA2,		// 正转速度
    NS_REG_FIXSPD_BCK = 0xA3,		// 反转速度

    // 配置参数存储
    NS_REG_SAVECFG = 0x180,	// 加载/存储系统配置参数
    NS_REG_SAVEPID = 0x190,	// 存储闭环调速 PID 参数
    NS_REG_SAVEFIX = 0x1A0,		// 存储预设速度参数
};

//AQMD BLS系列MODBUS参数
enum 
{
    // 设备信息(只读)
    REG_DEVID   = 0x00,		// 设备ID
    REG_VERSION = 0x01,		// 版本号
    REG_DEVNAME = 0x02,		// 设备名称
    REG_PWMMAX  = 0x0a,		// 最大PWM数值
    REG_PWMFREQ = 0x0b,		// PWM频率
    REG_ISETMAX = 0x0c,		// 最大电流
    REG_IRS		= 0x0d,		// 电流分辨率

    // 查询状态命令
    REG_PWMSTA = 0x20,		// 驱动器实时PWM输出
    REG_AMPSTA = 0x21,		// 电机实时电流 / 10
    REG_SPDSTA = 0x22,		// 电机实时换向频率 * 10
    //REG_SPDSTA = 0x23,		// 保留
    REG_POSSTA = 0x24,		// 电机实时位置高字节
    //REG_POSSTA = 0x25,	// 电机实时位置低字节
    REG_LEFTTIME = 0x26,		// 剩余完成时间高字节	
    //REG_LEFTTIME = 0x27,		// 剩余完成时间低字节	
    REG_IN1VTG = 0x28,		// IN1电压
    REG_IN2VTG = 0x29,		// IN2电压
    REG_IN3VTG = 0x2a,		// IN3电压
    REG_DIFVTG = 0x2b,		// IN1，IN2差分电压

    REG_SQ1LV = 0x2c,		// SQ1电平
    REG_SQ2LV = 0x2d,		// SQ2电平
    REG_INPWM = 0x2e,		// 输入PWM占空比
    REG_INFREQ = 0x2f,		// 输入脉冲频率
    REG_INPULSE = 0x30,		// 输入脉冲数量高字节
    //REG_INPULSE = 0x31,		// 输入脉冲数据量低字节
    REG_LOCKSTA = 0x32,		// 堵转状态
    REG_ERRSTA = 0x33,		// 错误状态
    REG_SPD = 0x34,			// 电机转速
    REG_SPDAUX = 0x35,		// 转速是否需要乘10

    // 调速命令
    REG_FORCESTOP  = 0x40,	// 停止命令 0: 停止后自锁 1: 停止后释放 2: 直接释放
    // 0x41					//	保留	
    REG_SETPWM = 0x42,		// 设定PWM
    REG_SETFREQ = 0x43,		// 设定恒速方式速度 * 10	
    REG_POSFREQ = 0x44,		// 设定位置方式速度 * 10
    REG_POSTYPE = 0x45,		// 设定位置类型 0:绝对, 1: 相对
    REG_SETPOS = 0x46,		// 设定位置高字节
    //REG_SETPOS = 0x47,	// 设定位置低字节

    // 调速参数
    REG_ACCUTIME = 0x50,	// PWM加速时间
    REG_ACCDTIME = 0x51,	// PWM减速时间
    REG_ACCUSPD =  0x52,	// 速度、位置方式加速加速度
    REG_ACCDSPD =  0x53,	// 速度、位置方式减速减速度	
    REG_SETRTPOS  =  0x54,    //设置当前位置数据
    REG_USESPDP =  0x58,	// 使速度参数立刻生效，否则这里的参数将在下次执行告诉命令时生效
    REG_RSTCNT =   0x5a,	// 复位脉冲计数器

    // 电机控制参数配置寄存器
    REG_DEFPWMUTIME = 0x60,
    REG_DEFPWMDTIME = 0x61,
    REG_MAXSPDACCU 	= 0x62,
    REG_DEFSPDACCU 	= 0x63,
    REG_MAXSPDACCD 	= 0x64,
    REG_DEFSPDACCD 	= 0x65,	
    REG_MAXFREQ	   	= 0x66,
    REG_DEFFREQ		= 0x67,
    REG_PWMOBRAKE 	= 0x68,

    // 参数设置-电流
    REG_AMPRATED = 0x6a,
    REG_AMPWORK = 0x6b,
    REG_AMPBRAKE = 0x6c,

    // 调速控制参数社会自
    REG_SPDCIRCLETYPE = 0x70,
    REG_POSCIRCLEERR = 0x71,
    REG_POSOVERREG 	= 0x72,
    REG_MOTORPOLENUM = 0x73,
    REG_MOTORGEARRATIO = 0x74,
    REG_MOTORLEARNED = 0x75,
    REG_DISRLEARN = 0x76,

    // 参数配置 - 调速、运动相关
    REG_SQxPOL = 0x80,	 // 限位触发极性
    REG_DIGPOL = 0x81,	 // 数字信号极性
    REG_POTTYPE = 0x82,	 // 电位器用法极性
    REG_PULTYPE = 0x83,	// 脉冲类型
    REG_ANATYPE = 0x84,	// 模拟量类型
    REG_DIGTYPE = 0x85,	// 数字量类型
    REG_POTBOTVAL = 0x86, // 电位器最小值
    REG_POTTOPVAL = 0x87, // 电位器最大值
    REG_ANABOTVAL = 0x88,	// 模拟量最小值
    REG_ANATOPVAL = 0x89,	// 模拟量最大值
    REG_DIGTHRE = 0x8a,		// 数字信号阈值
    REG_CMPDEADVOL = 0x8b,	// 电压比较死区	
    REG_PULMUL = 0x8c,		// 脉冲倍率	
    REG_PRVTIME = 0x8e,		// 堵转停止时间

    // 参数配置 - 波特率
    //REG_SERBAUD = 0x90,	 	// 波特率
    REG_SERBAUD = 0X91,
    REG_SERPARITY = 0x92,	// 串口校验方式
    REG_SERDEFMODE = 0x93,	// 串口方式下默认工作模式
    REG_SERDISCFG = 0x94,
    REG_SERLOSTTIME = 0x95,
    REG_ANA_K = 0x96,
    REG_ANA_B = 0x98,
    REG_PROHBITALARM = 0x99,
    // 往复位置控制	
    REG_RSTMODE = 0xa0,			// 复位模式
    REG_AI2USAGE = 0xa1,		// AI2用法
    REG_TOTALDIS = 0xa2,		// 总行程
    REG_RSTSPDCOARSE = 0xa4,  	// 复位粗调速度
    REG_RSTSPDFINE = 0xa5,	  	// 复位细调速度
    REG_FINALSPD = 0xa6,		// 默认速度	
    REG_RSTTST = 0xaa,	 		// 往复位置控制测试 0: 取消, 1:SQ2复位 2:SQ1复位 3:行程测量

    // 预设速度方式
    REG_FIXSPD_MODE = 0xb0,		// 工作模式
    REG_FIXSPD_CTRL = 0xb1,		// 控制方式
    REG_FIXSPD_FWD = 0xb2,		// 正转速度
    REG_FIXSPD_BCK = 0xb3,		// 反转速度

    // PID参数
    REG_PIDLOCK_KP = 0xba,		// 自锁KP
    REG_PIDLOCK_KI = 0xbc,		// 自锁KI
    REG_PIDLOCK_KD = 0xbe,		// 自锁KD
    // PID参数
    REG_PIDSPD_KP = 0xc0,	// 速度Kp系数
    REG_PIDSPD_KI = 0xc2,	// 速度Ki系数
    REG_PIDSPD_KD = 0xc4,	// 速度Kd系数
    REG_PIDPOS_KP = 0xc6,	// 位置Kp系数
    REG_PIDPOS_KI = 0xc8,	// 位置Ki系数
    REG_PIDPOS_KD = 0xca,	// 位置Kd系数
    REG_PID_T = 0xce,		// 节拍周期

    // 学习
    REG_STUTYPE = 0xe0,		// 学习类型
    REG_STUCMD = 0xe1,		// 学习命令
    REG_STUSTA = 0xe2,  	// 学习状态
    REG_SUBPROC = 0xe3,		// 正在学习的子过程
    REG_RSTNUM = 0xe4,		// 学习结果数据个数
    REG_RSTDATA = 0xe5,		// 学习结果数据起始
};

//定义命令执行情况
typedef enum
{
		CmdStop = 0,
		CmdProcessing = 1,
		CmdProSuccess = 2,
		CmdBreakParam = 3
}_CMD_PRO;

typedef enum
{
    MB_MRE_NO_ERR,                  /*!< no error. */
    MB_MRE_NO_REG,                  /*!< illegal register address. */
    MB_MRE_ILL_ARG,                 /*!< illegal argument. */
    MB_MRE_REV_DATA,                /*!< receive data error. */
    MB_MRE_TIMEDOUT,                /*!< timeout error occurred. */
    MB_MRE_MASTER_BUSY,             /*!< master is busy now. */
    MB_MRE_EXE_FUN                  /*!< execute function error. */
} eMBMasterReqErrCode;

extern unsigned char TimeOut,ErrCode;
extern unsigned char CurrentState;
extern unsigned char SentState,RecState,ABNormal,CMSentState;
extern uint16_t BreakDelay,LCMNum;

extern uint8_t KeyGetKey(uint8_t to);
extern void TIM2_Configuration(void);
extern void TIM3_Configuration(void);
extern void GetDriverRTInfo(void);

#endif

