#include "main.H"

#define USART_DMA_USING		1
#define USART_DMA_IDLE		0         //空闲标志

#define USART3_RX_BUF_MAX          50
#define USART3_TX_BUF_MAX          50
#define UART4_RX_BUF_MAX           12
#define UART4_TX_BUF_MAX           100 
#define USART6_RX_BUF_MAX          50

#define UART_QUEUE_BUF_MAX          100
#define UART_UPPER_QUEUE_MAX         20          //队列长度

uint8_t usSRegHoldBuf[255];
unsigned char RS485_buff[RS485_REC_BUFF_SIZE];//用于接收数据
unsigned int RS485_rec_counter = 0;//用于RS485接收计数
unsigned char RS485_sentbuff[8]={0x01,0x06,0x00,0x40,0x03,0xE8,0x00,0x00};
unsigned char ucMBFrame[10];
uint8_t RegSentBuf[SEN_BUFF_SIZE];

u8 Usart3RxBuf[USART3_RX_BUF_MAX];
u8 Usart3TxBuf[USART3_TX_BUF_MAX];
u8 Uart4RxBuf[UART4_RX_BUF_MAX];
u8 Uart4TxBuf[UART4_TX_BUF_MAX];
u8 Usart6RxBuf[USART6_RX_BUF_MAX];

u16 Usart3RxNum;
u16 Usart3TxNum;
u16 Uart4RxNum;
u16 Uart4TxLen;
u8 SendingFlagUart;
u16 Usart6RxNum;

typedef enum 
{
	kUART_QUEUE_IDLE = 0,              //没有要处理的数据
	kUART_QUEUE_FLAG,                  //有要处理的数据
}UART_QUEUE_CMD;

typedef struct  _usartQueueBuffer
{
	u8  uartQueueBuf[UART_QUEUE_BUF_MAX];        //发送BUF
	u16 uartQueueLen;                            //发送数据长度
	UART_QUEUE_CMD uartQueueCmdFlag;
}UsartQueueBuffer;
UsartQueueBuffer  UsartUpperRxBuf[UART_UPPER_QUEUE_MAX];  //接收数据队列 
UsartQueueBuffer  UsartUpperTxBuf[UART_UPPER_QUEUE_MAX];  //发送数据队列
u8   UsartTxQueueOrder = 0;  
u8   UsartRxQueueOrder = 0;
u8 rxUpperOrder = 0;
u8 sendUpperOrder = 0;

u8 ComUpperRxDataBufRcv[UART_QUEUE_BUF_MAX];   //接收数据BUFfalo

/***************               电机控制通信部分               ***************/
/* ----------------------- Defines ------------------------------------------*/
#define RS485_RX_EN 	GPIO_SetBits(GPIOE,GPIO_Pin_14)	//接收使能
#define RS485_TX_EN 	GPIO_ResetBits(GPIOE,GPIO_Pin_14) 	//发送使能

void MYDMA_Config(DMA_Stream_TypeDef *DMA_Streamx,u32 chx,u32 par,u32 mar,u16 ndtr)
{ 
 
	DMA_InitTypeDef  DMA_InitStructure;
	
	if((u32)DMA_Streamx > (u32)DMA2)//得到当前stream是属于DMA2还是DMA1
	{
	  RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA2,ENABLE);//DMA2时钟使能 
		
	}else 
	{
	  RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA1,ENABLE);//DMA1时钟使能 
	}
  DMA_DeInit(DMA_Streamx);
	
	while (DMA_GetCmdStatus(DMA_Streamx) != DISABLE){}//等待DMA可配置 
	
  /* 配置 DMA Stream */
  DMA_InitStructure.DMA_Channel = chx;  //通道选择
  DMA_InitStructure.DMA_PeripheralBaseAddr = par;//DMA外设地址
  DMA_InitStructure.DMA_Memory0BaseAddr = mar;//DMA 存储器0地址
  DMA_InitStructure.DMA_DIR = DMA_DIR_PeripheralToMemory;//外设到存储器模式
  DMA_InitStructure.DMA_BufferSize = ndtr;//数据传输量 
  DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;//外设非增量模式
  DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable;//存储器增量模式
  DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte;//外设数据长度:8位
  DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_Byte;//存储器数据长度:8位
  DMA_InitStructure.DMA_Mode = DMA_Mode_Circular;// 使用循环模式，不可采用普通模式，不知为何
  DMA_InitStructure.DMA_Priority = DMA_Priority_Medium;//中等优先级
  DMA_InitStructure.DMA_FIFOMode = DMA_FIFOMode_Disable;         
  DMA_InitStructure.DMA_FIFOThreshold = DMA_FIFOThreshold_Full;
  DMA_InitStructure.DMA_MemoryBurst = DMA_MemoryBurst_Single;//存储器突发单次传输
  DMA_InitStructure.DMA_PeripheralBurst = DMA_PeripheralBurst_Single;//外设突发单次传输
  DMA_Init(DMA_Streamx, &DMA_InitStructure);//初始化DMA Stream
	
} 
//开启一次DMA传输
//DMA_Streamx:DMA数据流,DMA1_Stream0~7/DMA2_Stream0~7 
//ndtr:数据传输量  
void MYDMA_Enable(DMA_Stream_TypeDef *DMA_Streamx,u16 ndtr)
{
	//修改传输参数（如数据量）前，必须先停止当前传输，否则可能导致数据错乱或配置失败（DMA 在运行中时部分寄存器不可写），关闭DMA传输  
	DMA_Cmd(DMA_Streamx, DISABLE);                      
	
	while (DMA_GetCmdStatus(DMA_Streamx) != DISABLE){}	//确保DMA可以被设置  
		
	DMA_SetCurrDataCounter(DMA_Streamx,ndtr);          //数据传输量  
 
	DMA_Cmd(DMA_Streamx, ENABLE);                      //开启DMA传输 
}	

//串口配置
void USART3_Configuration(uint32_t ulBaudRate)
{ 
	
	GPIO_InitTypeDef GPIO_InitStructure;
  	NVIC_InitTypeDef NVIC_InitStructure;
	USART_InitTypeDef USART_InitStructure;
	USART_ClockInitTypeDef USART_ClockInitStruct;
	
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOD | RCC_AHB1Periph_GPIOE, ENABLE);	
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART3, ENABLE);

  	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;       //PE14
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;  //推挽输出
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_14; 
	GPIO_Init(GPIOE, &GPIO_InitStructure);
    
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;    //复用
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP; //推挽输出
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_8; 
	GPIO_Init(GPIOD, &GPIO_InitStructure);
	GPIO_PinAFConfig(GPIOD,GPIO_PinSource8,GPIO_AF_USART3); 
    
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9;        
	GPIO_Init(GPIOD, &GPIO_InitStructure);                                                                                                                 
	GPIO_PinAFConfig(GPIOD,GPIO_PinSource9,GPIO_AF_USART3);
    
	USART_DeInit(USART3);	
	USART_StructInit(&USART_InitStructure);             //载入默认USART参数
	USART_ClockStructInit(&USART_ClockInitStruct);      //载入默认USART参数 
  	USART_ClockInit(USART3,&USART_ClockInitStruct);
    
  	USART_InitStructure.USART_BaudRate = ulBaudRate;    //设置波特率
	USART_InitStructure.USART_WordLength = USART_WordLength_9b;
	USART_InitStructure.USART_StopBits = USART_StopBits_1;
	USART_InitStructure.USART_Parity = USART_Parity_Even;
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
	USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
	USART_Init(USART3,&USART_InitStructure); 	

	NVIC_InitStructure.NVIC_IRQChannel = USART3_IRQn;	        
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_Init(&NVIC_InitStructure);
	
	USART_ITConfig(USART3, USART_IT_RXNE, ENABLE);
	USART_ClearITPendingBit(USART3, USART_IT_TC);//清除中断TC位
  	USART_Cmd(USART3, ENABLE);
	
  	RS485_TX_EN;	  
}

/***************               跟上位机通信部分               ***************/
/* ----------------------- Defines ------------------------------------------*/
#define RS_485_RX_EN() 	GPIO_SetBits(GPIOE,GPIO_Pin_0)	//接收使能
#define RS_485_TX_EN() 	GPIO_ResetBits(GPIOE,GPIO_Pin_0) 	//发送使能

//清空数据
void DriveUartBuffClearInit(u8* p,u16 BufferSize)
{
    memset(p,0,BufferSize);
}

/*初始化串口*/
void UART4_Configuration(uint32_t ulBaudRate)
{ 
  	GPIO_InitTypeDef        GPIO_InitStructure;
	USART_InitTypeDef       USART_InitStructure;
	DMA_InitTypeDef        DMA_InitStructure;
  	NVIC_InitTypeDef       NVIC_InitStructure;
	
  	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC | RCC_AHB1Periph_GPIOE, ENABLE);	
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_UART4, ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA1, ENABLE);
    
  	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;       //PE0
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;  //推挽输出
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0; 
	GPIO_Init(GPIOE, &GPIO_InitStructure);
    
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;    //复用
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP; //推挽输出
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10; 
	GPIO_Init(GPIOC, &GPIO_InitStructure);
	GPIO_PinAFConfig(GPIOC,GPIO_PinSource10,GPIO_AF_UART4); 
    
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_11;        
	GPIO_Init(GPIOC, &GPIO_InitStructure);                                                                                                                 
	GPIO_PinAFConfig(GPIOC,GPIO_PinSource11,GPIO_AF_UART4);
	

	USART_InitStructure.USART_BaudRate = ulBaudRate;//设置波特率
	USART_InitStructure.USART_WordLength = USART_WordLength_8b;
	USART_InitStructure.USART_StopBits = USART_StopBits_1;
	USART_InitStructure.USART_Parity = USART_Parity_No;//无检验
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
	USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
	USART_Init(UART4,&USART_InitStructure); 	
		
	NVIC_InitStructure.NVIC_IRQChannel = UART4_IRQn;
  	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority=0;
  	NVIC_InitStructure.NVIC_IRQChannelSubPriority =0;              
  	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;  
  	NVIC_Init(&NVIC_InitStructure);
	
	USART_ITConfig(UART4, USART_IT_RXNE, ENABLE); 
	
	DriveUartBuffClearInit(Uart4RxBuf,UART4_RX_BUF_MAX);			
	DriveUartBuffClearInit(Uart4TxBuf,UART4_TX_BUF_MAX);
	
	DMA_DeInit(DMA1_Stream2);	 
    /* 配置 DMA Stream */    
  	DMA_InitStructure.DMA_Channel             = DMA_Channel_4;               /* 配置DMA通道4 */
  	DMA_InitStructure.DMA_PeripheralBaseAddr  = (uint32_t)(&(UART4->DR));    /* 源 */
  	DMA_InitStructure.DMA_Memory0BaseAddr     = (uint32_t)Uart4RxBuf;        /* 目的 */
  	DMA_InitStructure.DMA_DIR                 = DMA_DIR_PeripheralToMemory;    /* 方向 */
  	DMA_InitStructure.DMA_BufferSize          = UART4_RX_BUF_MAX;                    /* 长度 */                  
  	DMA_InitStructure.DMA_PeripheralInc       = DMA_PeripheralInc_Disable;    /* 外设地址是否自增 */
  	DMA_InitStructure.DMA_MemoryInc           = DMA_MemoryInc_Enable;         /* 内存地址是否自增 */
  	DMA_InitStructure.DMA_PeripheralDataSize  = DMA_PeripheralDataSize_Byte;  /* 目的数据带宽 */
  	DMA_InitStructure.DMA_MemoryDataSize      = DMA_MemoryDataSize_Byte;      /* 源数据宽度 */
  	DMA_InitStructure.DMA_Mode                = DMA_Mode_Normal;              /* 单次传输模式/循环传输模式 */
  	DMA_InitStructure.DMA_Priority            = DMA_Priority_Medium;        /* DMA优先级 */
  	DMA_InitStructure.DMA_FIFOMode            = DMA_FIFOMode_Disable;          /* FIFO模式/直接模式 */
  	DMA_InitStructure.DMA_FIFOThreshold       = DMA_FIFOThreshold_HalfFull;   /* FIFO大小 */
  	DMA_InitStructure.DMA_MemoryBurst         = DMA_MemoryBurst_Single;       /* 单次传输 */
  	DMA_InitStructure.DMA_PeripheralBurst     = DMA_PeripheralBurst_Single;
  	DMA_Init(DMA1_Stream2, &DMA_InitStructure);

	NVIC_InitStructure.NVIC_IRQChannel = DMA1_Stream2_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;  
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 2;    
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;  
	NVIC_Init(&NVIC_InitStructure);	
	DMA_ITConfig(DMA1_Stream2,DMA_IT_TC,ENABLE);
  	DMA_ClearITPendingBit(DMA1_Stream2, DMA_IT_TCIF2); 
	NVIC_EnableIRQ(DMA1_Stream2_IRQn);
		
	DMA_DeInit(DMA1_Stream4); 		       
  /* 2.配置使用DMA发送数据 */
  DMA_InitStructure.DMA_Channel             = DMA_Channel_4;               /* 配置DMA通道 */
  DMA_InitStructure.DMA_PeripheralBaseAddr  = (uint32_t)(&(UART4->DR));   /* 目的 */
  DMA_InitStructure.DMA_Memory0BaseAddr     = (uint32_t)Uart4TxBuf;             /* 源 */
  DMA_InitStructure.DMA_DIR                 = DMA_DIR_MemoryToPeripheral;    /* 方向 */
  DMA_InitStructure.DMA_BufferSize          = UART4_TX_BUF_MAX;                    /* 长度 */                  
  DMA_InitStructure.DMA_PeripheralInc       = DMA_PeripheralInc_Disable;    /* 外设地址是否自增 */
  DMA_InitStructure.DMA_MemoryInc           = DMA_MemoryInc_Enable;         /* 内存地址是否自增 */
  DMA_InitStructure.DMA_PeripheralDataSize  = DMA_MemoryDataSize_Byte;      /* 目的数据带宽 */
  DMA_InitStructure.DMA_MemoryDataSize      = DMA_MemoryDataSize_Byte;      /* 源数据宽度 */
  DMA_InitStructure.DMA_Mode                = DMA_Mode_Normal;              /* 单次传输模式/循环传输模式 */
  DMA_InitStructure.DMA_Priority            = DMA_Priority_High;             /* DMA优先级 */
  DMA_InitStructure.DMA_FIFOMode            = DMA_FIFOMode_Disable;          /* FIFO模式/直接模式 */
  DMA_InitStructure.DMA_FIFOThreshold       = DMA_FIFOThreshold_HalfFull; /* FIFO大小 */
  DMA_InitStructure.DMA_MemoryBurst         = DMA_MemoryBurst_Single;       /* 单次传输 */
  DMA_InitStructure.DMA_PeripheralBurst     = DMA_PeripheralBurst_Single;
  DMA_Init(DMA1_Stream4, &DMA_InitStructure);

	NVIC_InitStructure.NVIC_IRQChannel                   = DMA1_Stream4_IRQn; 
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 2;
  	NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
  	NVIC_Init(&NVIC_InitStructure);		
  	DMA_ITConfig(DMA1_Stream4, DMA_IT_TC, ENABLE);
	DMA_ClearITPendingBit(DMA1_Stream4, DMA_IT_TCIF4);
	NVIC_EnableIRQ(DMA1_Stream4_IRQn);
	
	DMA_Cmd(DMA1_Stream2,DISABLE);
	DMA_Cmd(DMA1_Stream4, DISABLE);

	USART_Cmd(UART4, ENABLE);
	USART_DMACmd(UART4, USART_DMAReq_Rx, ENABLE); 
	USART_DMACmd(UART4, USART_DMAReq_Tx, ENABLE);

	RS_485_RX_EN();	
}

void DmaSendDataProc(DMA_Stream_TypeDef *DMA_Streamx,u16 dataLen)
{
 
	DMA_Cmd(DMA_Streamx, DISABLE);                      //关闭DMA传输
	
	while (DMA_GetCmdStatus(DMA_Streamx) != DISABLE)	//1234560
	{
		;
	}	//确保DMA可以被设置
	
	SendingFlagUart = USART_DMA_USING;

	DMA_SetCurrDataCounter(DMA_Streamx,dataLen);          //数据传输量 
 
	DMA_Cmd(DMA_Streamx, ENABLE);                      //开启DMA传输 		
}

/***************串口6发送函数*************************/
void Uart4_SendData(void)
{
	  if((sendUpperOrder != UsartTxQueueOrder) && (SendingFlagUart == USART_DMA_IDLE)) 
		{
			Uart4TxLen = UsartUpperTxBuf[sendUpperOrder].uartQueueLen;
			memcpy(Uart4TxBuf, &UsartUpperTxBuf[sendUpperOrder], Uart4TxLen);		
			DmaSendDataProc(DMA1_Stream4, Uart4TxLen);
			sendUpperOrder++;
			if(sendUpperOrder >= UART_UPPER_QUEUE_MAX)
			{
				sendUpperOrder = 0;
			}
		}		
}

//发送数据
void  UartSendData(u8 *sendData,u16 len)
{		
	memcpy(UsartUpperTxBuf[UsartTxQueueOrder].uartQueueBuf,sendData,len);
	UsartUpperTxBuf[UsartTxQueueOrder].uartQueueLen = len;
	UsartUpperTxBuf[UsartTxQueueOrder].uartQueueCmdFlag = kUART_QUEUE_FLAG;
	UsartTxQueueOrder++;
	if(UsartTxQueueOrder >= UART_UPPER_QUEUE_MAX)
	{
		UsartTxQueueOrder = 0;
	}	
}


u16 DriveUsartGetRecvData( u8 *rxbyte, u16 rxlenmax)
{
    u16 len = 0;

		len = rxlenmax;
		memcpy(rxbyte, Uart4RxBuf, len);//可能存在资源浪费
		Uart4RxNum = 0;
		DMA_SetCurrDataCounter(DMA1_Stream2, UART4_RX_BUF_MAX);
			
    return len;
}

//接收数据处理
//从接收队列中提取上位机发送的指令，解析指令类型（如读取 / 写入指令），生成对应的响应数据并回发给上位机
void ComUpperRxDataHandle(void)
{
	uint8_t pointer,indicator,j;
	uint32_t Crc32;
	
	if(UsartRxQueueOrder != rxUpperOrder)//接受一包数据中断标志位
	{
		// 1. 将队列中 rxUpperOrder 位置的数据包拷贝到接收处理缓冲区
		memcpy(ComUpperRxDataBufRcv,UsartUpperRxBuf[rxUpperOrder].uartQueueBuf,UsartUpperRxBuf[rxUpperOrder].uartQueueLen);
		// 2. 清空队列中该位置的旧数据（避免重复处理）
		memset(UsartUpperRxBuf[rxUpperOrder].uartQueueBuf, 0, UsartUpperRxBuf[rxUpperOrder].uartQueueLen);
		UsartUpperRxBuf[rxUpperOrder].uartQueueLen = 0;
		UsartUpperRxBuf[rxUpperOrder].uartQueueCmdFlag = kUART_QUEUE_IDLE;
		// 3. 更新已处理指针（循环队列）
		rxUpperOrder++;
		if(rxUpperOrder >= UART_UPPER_QUEUE_MAX)
		{
			rxUpperOrder = 0;
		}		
		switch(ComUpperRxDataBufRcv[3])
		{
			//上位机发送 0x03 指令时，希望读取设备中某段寄存器的数据，
			//目前查询没问题
			case 0x03:
			{
				RegSentBuf[0] = 0xFF;
				RegSentBuf[1] = 0xAA;
				RegSentBuf[2] = 0x00;
				RegSentBuf[3] = 0x03;
				RegSentBuf[4] = ComUpperRxDataBufRcv[5];//读取的数据长度
				pointer = ComUpperRxDataBufRcv[4];
				indicator = 5;
				for(j=0;j<ComUpperRxDataBufRcv[5];j++)
				{
					RegSentBuf[indicator++] = usSRegHoldBuf[pointer++];
				}
				Crc32 = PY_CRC_32_M(RegSentBuf,(ComUpperRxDataBufRcv[5]+5));
				RegSentBuf[ComUpperRxDataBufRcv[5]+5] = (Crc32>>24)&0xFF;
				RegSentBuf[ComUpperRxDataBufRcv[5]+6] = (Crc32>>16)&0xFF;
				RegSentBuf[ComUpperRxDataBufRcv[5]+7] = (Crc32>>8)&0xFF;
				RegSentBuf[ComUpperRxDataBufRcv[5]+8] = Crc32&0xFF;
				RegSentBuf[ComUpperRxDataBufRcv[5]+9] = 0x0D;
				RegSentBuf[ComUpperRxDataBufRcv[5]+10] = 0x0A;	
				UartSendData(RegSentBuf,(ComUpperRxDataBufRcv[5]+11));
			}break;
			case 0x06:
			{
				usSRegHoldBuf[ComUpperRxDataBufRcv[4]]=ComUpperRxDataBufRcv[5];
				RegSentBuf[0] = 0xFF;
				RegSentBuf[1] = 0xAA;
				RegSentBuf[2] = 0x00;
				RegSentBuf[3] = 0x06;
				RegSentBuf[4] = ComUpperRxDataBufRcv[4];
				RegSentBuf[5] = ComUpperRxDataBufRcv[5];
				Crc32 = PY_CRC_32_M(RegSentBuf,6);
				RegSentBuf[6] = (Crc32>>24)&0xFF;
				RegSentBuf[7] = (Crc32>>16)&0xFF;
				RegSentBuf[8] = (Crc32>>8)&0xFF;
				RegSentBuf[9] = Crc32&0xFF;
				RegSentBuf[10] = 0x0D;
				RegSentBuf[11] = 0x0A;
				UartSendData(RegSentBuf,12);
			}break;	
			default: break;
		}
	}
}

 //串口6接收完成中断(一般不会进入此中断，除非DMA缓存区满，接收到的数据在串口空闲中断里面处理)


/***************               跟陀螺仪通信部分               ***************/
/* ------------------------------- Defines ---------------------------------*/
/*初始化串口*/
void USART6_Configuration(uint32_t ulBaudRate)
{
    GPIO_InitTypeDef GPIO_InitStructure;
	USART_InitTypeDef USART_InitStructure;
	USART_ClockInitTypeDef USART_ClockInitStruct;
	NVIC_InitTypeDef NVIC_InitStructure;

    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC,ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART6,ENABLE);
	
	/*确保 USART6 从初始状态开始配置，避免残留的旧配置影响新参数*/
    USART_DeInit(USART6);
    USART_StructInit(&USART_InitStructure);//载入默认USART参数
	USART_ClockStructInit(&USART_ClockInitStruct);//载入默认USART参数 
	
    /*USART6 的收发引脚需配置为 “复用功能”（由 USART6 外设控制，而非普通 GPIO）*/
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;    //复用
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP; //推挽输出
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
	
	// 配置 PC6 为 USART6_TX 引脚
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6;        
	GPIO_Init(GPIOC, &GPIO_InitStructure);                                                                                                                 
	GPIO_PinAFConfig(GPIOC,GPIO_PinSource6,GPIO_AF_USART6);
	
    // 配置 PC7 为 USART6_RX 引脚
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_7;        
	GPIO_Init(GPIOC, &GPIO_InitStructure);                                                                                                                 
	GPIO_PinAFConfig(GPIOC,GPIO_PinSource7,GPIO_AF_USART6);
    
    USART_ClockInit(USART6,&USART_ClockInitStruct);

    USART_InitStructure.USART_BaudRate = ulBaudRate;//设置波特率
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;     //设定传输数据位数
    USART_InitStructure.USART_StopBits = USART_StopBits_1;    	    //设定停止位个数
    USART_InitStructure.USART_Parity = USART_Parity_No ;      	    //不用校验位
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
	USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
	USART_Init(USART6,&USART_InitStructure);

    NVIC_InitStructure.NVIC_IRQChannel = USART6_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    USART_ITConfig(USART6, USART_IT_IDLE, ENABLE);
	USART_ClearITPendingBit(USART6, USART_IT_TC);//清除中断TC位
	
	MYDMA_Config(DMA2_Stream1,DMA_Channel_5,(u32)&USART6->DR,(u32)Usart6RxBuf,USART6_RX_BUF_MAX);
	USART_DMACmd(USART6,USART_DMAReq_Rx,ENABLE);   //使能串口6 DMA接收
	USART_Cmd(USART6, ENABLE);
	MYDMA_Enable(DMA2_Stream1,USART6_RX_BUF_MAX);
    
}

//使用USART3进行 485数据发送
//send_buff，发送的数据；length 数据长度
void RS485_Motor_Send(unsigned char *send_buff,unsigned int length)
{
	unsigned int i = 0;	
	delay(1050);		//稍作延时，注意延时的长短根据波特率来定，波特率越小，延时应该越长
	USART_ClearFlag(USART3,USART_FLAG_TC);//清除发送完成的标志，为新的发送做准备
	for(i = 0;i < length;i ++)
	{		
		USART_SendData(USART3, send_buff[i]);
		/*USART_FLAG_TC：是 USART 外设的一个状态标志位（Transmission Complete，发送完成标志）。
		当串口成功发送完一个字节的数据后，硬件会自动将该标志位置为SET（1）；
		未发送完成时，该标志位为RESET（0）。*/
		while (USART_GetFlagStatus(USART3, USART_FLAG_TC) == RESET);
	}
	delay(1050);
	RS485_RX_EN;//接收使能
}
//modbus主机读取保持寄存器请求
//功能是构建符合 Modbus RTU 协议的 “读取保持寄存器” 数据帧，并通过 RS485 发送给从机，同时返回请求的错误状态。
//ucSndAddr:从机地址;usRegAddr：目标寄存器地址;usNRegs：读取数量
eMBMasterReqErrCode ReqReadHoldingRegister( UCHAR ucSndAddr, USHORT usRegAddr, USHORT usNRegs )
{
		UCHAR ModbusDataLong;//存储发送帧的数据长度
		USHORT  ucMBFrameCRC;//存储发送帧的校验码
    eMBMasterReqErrCode    eErrStatus = MB_MRE_NO_ERR;
	//从机地址超出从及数量限制，返回MB_MRE_ILL_ARG，非法指令
	//
    if ( ucSndAddr > MB_MASTER_TOTAL_SLAVE_NUM ) eErrStatus = MB_MRE_ILL_ARG;
    else
    {
    		//帧总长度固定为 8 字节（Modbus 0x03 功能码的请求帧长度是固定的）
			ucMBFrame[MB_PDU_ADDR_OFF]                = ucSndAddr;
			ucMBFrame[MB_PDU_FUNC_OFF]                = MB_FUNC_READ_HOLDING_REGISTER;//03主机读从机功能码
			ucMBFrame[MB_PDU_REQ_READ_ADDR_OFF]       = usRegAddr >> 8;
			ucMBFrame[MB_PDU_REQ_READ_ADDR_OFF + 1]   = usRegAddr;
			ucMBFrame[MB_PDU_REQ_READ_REGCNT_OFF]     = usNRegs >> 8;
			ucMBFrame[MB_PDU_REQ_READ_REGCNT_OFF + 1] = usNRegs;
			ucMBFrameCRC                              = usMBCRC16(&ucMBFrame[0],6);
			ucMBFrame[MB_PDU_REQ_READ_MBCRC_OFF]      = ucMBFrameCRC  & 0x00FF;
			ucMBFrame[MB_PDU_REQ_READ_MBCRC_OFF + 1]  = ucMBFrameCRC >> 8;
			ModbusDataLong  =  MB_PDU_SIZE_MIN + MB_PDU_REQ_READ_SIZE + MB_PDU_REQ_READ_CRC_SIZE;
			
			RS485_Motor_Send( ucMBFrame,ModbusDataLong);
    }
		return eErrStatus;		
}

void rs485_receive_data(void)
{
		if(RS485_buff[1] == MB_FUNC_READ_HOLDING_REGISTER)//如果是主机读取从机功能码03
		{
			//GetDriverRTInfo这个函数中已经将SentState的值改变
			switch(SentState)
			{
				case 0x01://查询实时PWM
				{
					usSRegHoldBuf[BEDHydraulicRPM] = RS485_buff[3];
					usSRegHoldBuf[BEDHydraulicRPM+1] = RS485_buff[4];
					RecState = 1;
				}break;
				case 0x02://查询实时电流
				{
					usSRegHoldBuf[BEDYeYCurrent] = RS485_buff[3];
					usSRegHoldBuf[BEDYeYCurrent+1] = RS485_buff[4];
					RecState = 2;
				}break;	
				case 0x03://查询实时速度
				{
					usSRegHoldBuf[BEDFZZCurSPD] = RS485_buff[3];
					usSRegHoldBuf[BEDFZZCurSPD+1] = RS485_buff[4];
					RecState = 3;
				}break;	
				case 0x04:   //查询实时电流           
				{
					usSRegHoldBuf[BEDFZZCurrent] = RS485_buff[3];
					usSRegHoldBuf[BEDFZZCurrent+1] = RS485_buff[4];
					RecState = 4;
				}break;
				case 0x05:     //查询错误报警信息   
				{
					usSRegHoldBuf[BEDFZZErrAlarm] = RS485_buff[3];
					usSRegHoldBuf[BEDFZZErrAlarm+1] = RS485_buff[4];
					RecState = 5;								
				}break;
				case 0x06:		//查询实时速度
				{
					usSRegHoldBuf[BEDZZZCurSPD] = RS485_buff[3];
					usSRegHoldBuf[BEDZZZCurSPD+1] = RS485_buff[4];
					RecState = 6;	
				}break;
				case 0x07:		//查询按键状态
				{
					usSRegHoldBuf[ArmDragKEYSTATE] = RS485_buff[3];
					usSRegHoldBuf[ArmDragKEYSTATE+1] = RS485_buff[4];
					RecState = 7;	
				}break;
				default: break;
			}
		}
		else if(RS485_buff[1] == MB_FUNC_WRITE_REGISTER)//如果是主机写入从机功能码06
		{
			switch(SentState)
			{
				case 0x08:
				{
					usSRegHoldBuf[RecYeYSetSPD] = RS485_buff[4];
					usSRegHoldBuf[RecYeYSetSPD+1] = RS485_buff[5];
					RecState = 0x08;
				}break;
				case 0x09:
				{
					usSRegHoldBuf[RecZzzSetSPD] = RS485_buff[4];
					usSRegHoldBuf[RecZzzSetSPD+1] = RS485_buff[5];
					RecState = 0x09;
				}break;	
				case 0x0A:
				{
					usSRegHoldBuf[RecFzzSetSPD] = RS485_buff[4];
					usSRegHoldBuf[RecFzzSetSPD+1] = RS485_buff[5];
					RecState = 0x0A;
				}break;	
				case 0x0B:             
				{
					usSRegHoldBuf[RecPedSetSPD] = RS485_buff[4];
					usSRegHoldBuf[RecPedSetSPD+1] = RS485_buff[5];
					RecState = 0x0B;
				}break;
				case 0x0C:        
				{
					usSRegHoldBuf[RecHreSetSPD] = RS485_buff[4];
					usSRegHoldBuf[RecHreSetSPD+1] = RS485_buff[5];
					RecState = 0x0C;								
				}break;
				default: break;
			}
			CMSentState = 0;				
		}
		else ABNormal = RS485_buff[2];
		RS485_rec_counter = 0;
		RS485_TX_EN;		//485发送使能 	
		ToggleLED(LED2);
}

//串口接收中断
void USART3_IRQHandler(void)  
{
	USART_ClearFlag(USART3,USART_FLAG_TC);
	if(USART_GetITStatus(USART3, USART_IT_RXNE) != RESET)//接收到了数据
	{	
			USART_ClearITPendingBit(USART3, USART_IT_RXNE);						
		if (RS485_rec_counter < RS485_REC_BUFF_SIZE)         /* 缓冲区未满 */
      	{
        	 RS485_buff[RS485_rec_counter] = USART_ReceiveData(USART3);
			 if(((RS485_rec_counter == 0)&&((RS485_buff[RS485_rec_counter]>0x05)||(RS485_buff[RS485_rec_counter]<0x01)))) return;
			else RS485_rec_counter++;              /* 接收数据增加1 */                               
      	}
		else RS485_rec_counter = 0;
	}
	if(USART_GetITStatus(USART3, USART_IT_TC) == SET)
	{
		USART_ClearITPendingBit(USART3, USART_IT_TC);		
	}
}

uint32_t PY_CRC_32_M(uint8_t *di, uint32_t len)
{
  uint32_t crc_poly = 0xEDB88320;  //Inversion bit sequence of 0x04C11DB7  
	uint32_t data_t = 0xFFFFFFFF; //initial value

	for(uint32_t i=0; i<len; i++)
	{
		data_t ^=  di[i];
    for (int8_t j = 8; j > 0; --j)
    {
       data_t = (data_t >> 1) ^ ((data_t & 1)? crc_poly: 0);
    }
	}
	return data_t ^ 0xFFFFFFFF;
}

 //串口4接收完成中断
void DMA1_Stream2_IRQHandler(void)
{
	//清除标志
	if(DMA_GetFlagStatus(DMA1_Stream2,DMA_FLAG_TCIF2)!=RESET)//等待DMA2_Steam2传输完成
	{ 
		DMA_ClearITPendingBit(DMA1_Stream2, DMA_IT_TCIF2);
		RS_485_TX_EN();		//485发送使能
		DMA_Cmd(DMA1_Stream2, DISABLE); //关闭DMA,防止处理期间有数据
		Uart4RxNum = UART4_RX_BUF_MAX - DMA_GetCurrDataCounter(DMA1_Stream2);
	
		UsartUpperRxBuf[UsartRxQueueOrder].uartQueueLen = Uart4RxNum;
		DriveUsartGetRecvData(UsartUpperRxBuf[UsartRxQueueOrder].uartQueueBuf,Uart4RxNum);
		UsartUpperRxBuf[UsartRxQueueOrder].uartQueueCmdFlag = kUART_QUEUE_FLAG;		
		UsartRxQueueOrder++;
		if(UsartRxQueueOrder >= UART_UPPER_QUEUE_MAX)
		{
				UsartRxQueueOrder = 0;
		}
		ComUpperRxDataHandle();		
		DMA_ClearFlag(DMA1_Stream2,DMA_FLAG_TCIF2 | DMA_FLAG_FEIF2 | DMA_FLAG_DMEIF2 | DMA_FLAG_TEIF2 | DMA_FLAG_HTIF2);//清除DMA1_Steam0传输完成标志
		DMA_Cmd(DMA1_Stream2, ENABLE);     //打开DMA,		
		Uart4_SendData();	
	}
}


//串口4发送完成中断
void DMA1_Stream4_IRQHandler(void)
{
	//清除标志
	if(DMA_GetFlagStatus(DMA1_Stream4,DMA_FLAG_TCIF4)!=RESET)//等待DMA1_Steam3传输完成
	{ 
		DMA_Cmd(DMA1_Stream4, DISABLE); //关闭DMA,防止处理期间有数据
		SendingFlagUart = USART_DMA_IDLE;
		DMA_ClearFlag(DMA1_Stream4,DMA_FLAG_TCIF4);//清除DMA2_Steam7传输完成标志		
	}
	while(!USART_GetFlagStatus(UART4, USART_FLAG_TC));
	delay(1050);
	RS_485_RX_EN();
	ToggleLED(LED3);
}
//上位机接收中断
void UART4_IRQHandler(void)
{	
	//用于判断是否接收完一包数据.
	if (USART_GetITStatus(UART4, USART_IT_RXNE)==SET)
	{
		USART_ClearITPendingBit(UART4, USART_IT_RXNE);
		DMA_Cmd(DMA1_Stream2, DISABLE); //关闭DMA,防止处理期间有数据
		DMA_SetCurrDataCounter(DMA1_Stream2, UART4_RX_BUF_MAX);
		DMA_Cmd(DMA1_Stream2, ENABLE);     //打开DMA,			
	} 
}

uint8_t data[64]={0};
uint8_t len = 0;
static double mul = 180/32768.0;
static float Roll,Pitch;
int16_t BED_XANGLE,BED_YANGLE;

void USART6_IRQHandler(void)
{
  if(USART_GetITStatus(USART6, USART_IT_IDLE) != RESET)//接收到了数据
	{	
			USART_ReceiveData(USART6);						
			Usart6RxNum = USART6_RX_BUF_MAX-DMA_GetCurrDataCounter(DMA2_Stream1);	//算出接本帧数据长度
			memcpy(data, Usart6RxBuf, Usart6RxNum);
			Usart6RxNum = 0;
			while((data[len] != 0x55)||(data[len+1] != 0x53)){ len++; }
			if(data[len+1] == 0x53)	
			{
         Roll = -(short)(data[len+3]<<8 | data[len+2]);
				 Roll = Roll*mul;
									
				 Pitch = (short)(data[len+5]<<8 | data[len+4]);
				 Pitch = Pitch*mul;

				 BED_XANGLE = (short)(Roll*10);
				 BED_YANGLE = (short)(Pitch*10);
				 usSRegHoldBuf[BEDCurrentXAngle] = (BED_XANGLE>>8);
				 usSRegHoldBuf[BEDCurrentXAngle+1] = (BED_XANGLE&0xFF);
				 usSRegHoldBuf[BEDCurrentYAngle] = (BED_YANGLE>>8);
				 usSRegHoldBuf[BEDCurrentYAngle+1] = (BED_YANGLE&0xFF);
				 memset(data, 0,33);
      }
			USART_ClearITPendingBit(USART6, USART_IT_IDLE);
			MYDMA_Enable(DMA2_Stream1,USART6_RX_BUF_MAX);  
	}
}

