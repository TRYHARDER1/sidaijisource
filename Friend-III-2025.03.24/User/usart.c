#include "main.H"

#define USART_DMA_USING		1
#define USART_DMA_IDLE		0         //绌洪棽鏍囧織

#define USART3_RX_BUF_MAX          50
#define USART3_TX_BUF_MAX          50
#define UART4_RX_BUF_MAX           12
#define UART4_TX_BUF_MAX           100 
#define USART6_RX_BUF_MAX          50
#define UART4_FRAME_HEADER0        0xFF
#define UART4_FRAME_HEADER1        0xAA
#define UART4_FRAME_HEADER2        0x00
#define UART4_FRAME_FIXED_LEN      12
#define MB_READ_RESP_LEN           7U
#define MB_WRITE_RESP_LEN          8U
#define MB_EXCEPTION_RESP_LEN      5U
#define MB_EXCEPTION_MASK          0x80U

#define UART_QUEUE_BUF_MAX          100
#define UART_UPPER_QUEUE_MAX         20          //闃熷垪闀垮害

uint8_t usSRegHoldBuf[255];
unsigned char RS485_buff[RS485_REC_BUFF_SIZE];//鐢ㄤ簬鎺ユ敹鏁版嵁
unsigned int RS485_rec_counter = 0;//鐢ㄤ簬RS485鎺ユ敹璁℃暟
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
	kUART_QUEUE_IDLE = 0,              //娌℃湁瑕佸鐞嗙殑鏁版嵁
	kUART_QUEUE_FLAG,                  //鏈夎澶勭悊鐨勬暟鎹?
}UART_QUEUE_CMD;

typedef struct  _usartQueueBuffer
{
	u8  uartQueueBuf[UART_QUEUE_BUF_MAX];        //鍙戦€丅UF
	u16 uartQueueLen;                            //鍙戦€佹暟鎹暱搴?
	UART_QUEUE_CMD uartQueueCmdFlag;
}UsartQueueBuffer;
UsartQueueBuffer  UsartUpperRxBuf[UART_UPPER_QUEUE_MAX];  //鎺ユ敹鏁版嵁闃熷垪 
UsartQueueBuffer  UsartUpperTxBuf[UART_UPPER_QUEUE_MAX];  //鍙戦€佹暟鎹槦鍒?
u8   UsartTxQueueOrder = 0;  
u8   UsartRxQueueOrder = 0;
u8 rxUpperOrder = 0;
u8 sendUpperOrder = 0;

u8 ComUpperRxDataBufRcv[UART_QUEUE_BUF_MAX];   //鎺ユ敹鏁版嵁BUFfalo
static uint8_t gUpperRxStreamBuf[UART_QUEUE_BUF_MAX];
static uint16_t gUpperRxStreamLen = 0U;

/***************               鐢垫満鎺у埗閫氫俊閮ㄥ垎               ***************/
/* ----------------------- Defines ------------------------------------------*/
#define RS485_RX_EN 	GPIO_SetBits(GPIOE,GPIO_Pin_14)	//鎺ユ敹浣胯兘
#define RS485_TX_EN 	GPIO_ResetBits(GPIOE,GPIO_Pin_14) 	//鍙戦€佷娇鑳?
static void ClearRs485Frame(void)
{
	memset(RS485_buff,0,sizeof(RS485_buff));
	RS485_rec_counter = 0;
}

static uint8_t GetRs485ExpectedFrameLen(const unsigned char *frame, unsigned int frameLen)
{
	if(frameLen < 2U)
	{
		return 0U;
	}

	if(frame[1] == MB_FUNC_READ_HOLDING_REGISTER)
	{
		return MB_READ_RESP_LEN;
	}

	if(frame[1] == MB_FUNC_WRITE_REGISTER)
	{
		return MB_WRITE_RESP_LEN;
	}

	if((frame[1] == (MB_FUNC_READ_HOLDING_REGISTER | MB_EXCEPTION_MASK)) ||
	   (frame[1] == (MB_FUNC_WRITE_REGISTER | MB_EXCEPTION_MASK)))
	{
		return MB_EXCEPTION_RESP_LEN;
	}

	return 0U;
}

static uint8_t Rs485FrameCrcOk(const unsigned char *frame, uint8_t frameLen)
{
	uint16_t frameCrc;
	uint16_t calcCrc;

	if(frameLen < 3U)
	{
		return FALSE;
	}

	frameCrc = ((uint16_t)frame[frameLen - 1] << 8) | frame[frameLen - 2];
	calcCrc = usMBCRC16((uint8_t *)frame, (uint8_t)(frameLen - 2U));

	return (frameCrc == calcCrc) ? TRUE : FALSE;
}

static uint8_t UpperFrameValid(const uint8_t *frame, uint16_t frameLen)
{
	uint32_t frameCrc;
	uint32_t calcCrc;

	if(frameLen != UART4_FRAME_FIXED_LEN)
	{
		return FALSE;
	}

	if((frame[0] != UART4_FRAME_HEADER0) ||
	   (frame[1] != UART4_FRAME_HEADER1) ||
	   (frame[2] != UART4_FRAME_HEADER2) ||
	   (frame[10] != 0x0D) ||
	   (frame[11] != 0x0A))
	{
		return FALSE;
	}

	calcCrc = PY_CRC_32_M((uint8_t *)frame, 6U);
	frameCrc = ((uint32_t)frame[6] << 24) |
	           ((uint32_t)frame[7] << 16) |
	           ((uint32_t)frame[8] << 8) |
	           frame[9];

	return (frameCrc == calcCrc) ? TRUE : FALSE;
}

static void MarkUpperFrameAlive(void)
{
	gUpperCommValid = 1U;
	gUpperCommLost = 0U;
	gLastUpperFrameTick = gPeriodicTaskTicks50ms;
}

static void RequestControlTaskPasses(uint8_t passCount)
{
	if(gControlTaskPending < passCount)
	{
		gControlTaskPending = passCount;
	}
}

static uint8_t UpperWriteTouchesMotion(uint8_t regAddr)
{
	switch(regAddr)
	{
		case BEDRunControl:
		case BEDZZZControl:
		case BEDFZZControl:
		case BEDPedalOrder:
		case BEDHeadrestOrder:
		case BEDEmergency:
		case BEDUpPWM:
		case BEDDownPWM:
		case BEDHeadUpPWM:
		case BEDTailUpPWM:
		case BEDLeftLowPWM:
		case BEDRightLowPWM:
			return TRUE;
		default:
			return FALSE;
	}
}

static void HandleUpperWriteSideEffects(uint8_t regAddr, uint8_t value)
{
	if(UpperWriteTouchesMotion(regAddr) == FALSE)
	{
		return;
	}

	if((regAddr == BEDEmergency) && (value != 0U))
	{
		RequestControlTaskPasses(5U);
		return;
	}

	if((regAddr == BEDRunControl) && (value == CMD_BED_STOP))
	{
		RequestControlTaskPasses(5U);
		return;
	}

	RequestControlTaskPasses(1U);
}

void RS485_ResetChannel(void)
{
	ClearRs485Frame();
	RS485_TX_EN;
}

void CancelPendingRs485Read(void)
{
	gPendingRs485ReadState = 0U;
}

void UpdateDownstreamLinkState(uint8_t sentState, uint8_t online)
{
	uint8_t linkMask = 0U;

	switch(sentState)
	{
		case 0x01: linkMask = 1U << 0; break;
		case 0x02: linkMask = 1U << 1; break;
		case 0x03: linkMask = 1U << 2; break;
		case 0x04: linkMask = 1U << 3; break;
		case 0x05: linkMask = 1U << 4; break;
		case 0x06: linkMask = 1U << 5; break;
		case 0x07: linkMask = 1U << 6; break;
		case 0x0D: linkMask = 1U << 7; break;
		default:
			break;
	}

	if(linkMask == 0U)
	{
		return;
	}

	if(online != 0U)
	{
		usSRegHoldBuf[BEDMachineLink + 1] &= (uint8_t)(~linkMask);
	}
	else
	{
		usSRegHoldBuf[BEDMachineLink + 1] |= linkMask;
	}
}

void MYDMA_Config(DMA_Stream_TypeDef *DMA_Streamx,u32 chx,u32 par,u32 mar,u16 ndtr)
{ 
 
	DMA_InitTypeDef  DMA_InitStructure;
	
	if((u32)DMA_Streamx > (u32)DMA2)//寰楀埌褰撳墠stream鏄睘浜嶥MA2杩樻槸DMA1
	{
	  RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA2,ENABLE);//DMA2鏃堕挓浣胯兘 
		
	}else 
	{
	  RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA1,ENABLE);//DMA1鏃堕挓浣胯兘 
	}
  DMA_DeInit(DMA_Streamx);
	
	while (DMA_GetCmdStatus(DMA_Streamx) != DISABLE){}//绛夊緟DMA鍙厤缃?
	
  /* 閰嶇疆 DMA Stream */
  DMA_InitStructure.DMA_Channel = chx;  //閫氶亾閫夋嫨
  DMA_InitStructure.DMA_PeripheralBaseAddr = par;//DMA澶栬鍦板潃
  DMA_InitStructure.DMA_Memory0BaseAddr = mar;//DMA 瀛樺偍鍣?鍦板潃
  DMA_InitStructure.DMA_DIR = DMA_DIR_PeripheralToMemory;//澶栬鍒板瓨鍌ㄥ櫒妯″紡
  DMA_InitStructure.DMA_BufferSize = ndtr;//鏁版嵁浼犺緭閲?
  DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;//澶栬闈炲閲忔ā寮?
  DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable;//瀛樺偍鍣ㄥ閲忔ā寮?
  DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte;//澶栬鏁版嵁闀垮害:8浣?
  DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_Byte;//瀛樺偍鍣ㄦ暟鎹暱搴?8浣?
  DMA_InitStructure.DMA_Mode = DMA_Mode_Circular;// 浣跨敤寰幆妯″紡锛屼笉鍙噰鐢ㄦ櫘閫氭ā寮忥紝涓嶇煡涓轰綍
  DMA_InitStructure.DMA_Priority = DMA_Priority_Medium;//涓瓑浼樺厛绾?
  DMA_InitStructure.DMA_FIFOMode = DMA_FIFOMode_Disable;         
  DMA_InitStructure.DMA_FIFOThreshold = DMA_FIFOThreshold_Full;
  DMA_InitStructure.DMA_MemoryBurst = DMA_MemoryBurst_Single;//瀛樺偍鍣ㄧ獊鍙戝崟娆′紶杈?
  DMA_InitStructure.DMA_PeripheralBurst = DMA_PeripheralBurst_Single;//澶栬绐佸彂鍗曟浼犺緭
  DMA_Init(DMA_Streamx, &DMA_InitStructure);//鍒濆鍖朌MA Stream
	
} 
//寮€鍚竴娆MA浼犺緭
//DMA_Streamx:DMA鏁版嵁娴?DMA1_Stream0~7/DMA2_Stream0~7 
//ndtr:鏁版嵁浼犺緭閲? 
void MYDMA_Enable(DMA_Stream_TypeDef *DMA_Streamx,u16 ndtr)
{
	//淇敼浼犺緭鍙傛暟锛堝鏁版嵁閲忥級鍓嶏紝蹇呴』鍏堝仠姝㈠綋鍓嶄紶杈擄紝鍚﹀垯鍙兘瀵艰嚧鏁版嵁閿欎贡鎴栭厤缃け璐ワ紙DMA 鍦ㄨ繍琛屼腑鏃堕儴鍒嗗瘎瀛樺櫒涓嶅彲鍐欙級锛屽叧闂璂MA浼犺緭  
	DMA_Cmd(DMA_Streamx, DISABLE);                      
	
	while (DMA_GetCmdStatus(DMA_Streamx) != DISABLE){}	//纭繚DMA鍙互琚缃? 
		
	DMA_SetCurrDataCounter(DMA_Streamx,ndtr);          //鏁版嵁浼犺緭閲? 
 
	DMA_Cmd(DMA_Streamx, ENABLE);                      //寮€鍚疍MA浼犺緭 
}	

//涓插彛閰嶇疆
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
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;  //鎺ㄦ尳杈撳嚭
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_14; 
	GPIO_Init(GPIOE, &GPIO_InitStructure);
    
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;    //澶嶇敤
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP; //鎺ㄦ尳杈撳嚭
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_8; 
	GPIO_Init(GPIOD, &GPIO_InitStructure);
	GPIO_PinAFConfig(GPIOD,GPIO_PinSource8,GPIO_AF_USART3); 
    
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9;        
	GPIO_Init(GPIOD, &GPIO_InitStructure);                                                                                                                 
	GPIO_PinAFConfig(GPIOD,GPIO_PinSource9,GPIO_AF_USART3);
    
	USART_DeInit(USART3);	
	USART_StructInit(&USART_InitStructure);             //杞藉叆榛樿USART鍙傛暟
	USART_ClockStructInit(&USART_ClockInitStruct);      //杞藉叆榛樿USART鍙傛暟 
  	USART_ClockInit(USART3,&USART_ClockInitStruct);
    
  	USART_InitStructure.USART_BaudRate = ulBaudRate;    //璁剧疆娉㈢壒鐜?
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
	USART_ClearITPendingBit(USART3, USART_IT_TC);//娓呴櫎涓柇TC浣?
  	USART_Cmd(USART3, ENABLE);
	
  	RS485_TX_EN;	  
}

/***************               璺熶笂浣嶆満閫氫俊閮ㄥ垎               ***************/
/* ----------------------- Defines ------------------------------------------*/
#define RS_485_RX_EN() 	GPIO_SetBits(GPIOE,GPIO_Pin_0)	//鎺ユ敹浣胯兘
#define RS_485_TX_EN() 	GPIO_ResetBits(GPIOE,GPIO_Pin_0) 	//鍙戦€佷娇鑳?

//娓呯┖鏁版嵁
void DriveUartBuffClearInit(u8* p,u16 BufferSize)
{
    memset(p,0,BufferSize);
}

/*鍒濆鍖栦覆鍙?/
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
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;  //鎺ㄦ尳杈撳嚭
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0; 
	GPIO_Init(GPIOE, &GPIO_InitStructure);
    
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;    //澶嶇敤
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP; //鎺ㄦ尳杈撳嚭
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10; 
	GPIO_Init(GPIOC, &GPIO_InitStructure);
	GPIO_PinAFConfig(GPIOC,GPIO_PinSource10,GPIO_AF_UART4); 
    
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_11;        
	GPIO_Init(GPIOC, &GPIO_InitStructure);                                                                                                                 
	GPIO_PinAFConfig(GPIOC,GPIO_PinSource11,GPIO_AF_UART4);
	

	USART_InitStructure.USART_BaudRate = ulBaudRate;//璁剧疆娉㈢壒鐜?
	USART_InitStructure.USART_WordLength = USART_WordLength_8b;
	USART_InitStructure.USART_StopBits = USART_StopBits_1;
	USART_InitStructure.USART_Parity = USART_Parity_No;//鏃犳楠?
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
	USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
	USART_Init(UART4,&USART_InitStructure); 	
		
	NVIC_InitStructure.NVIC_IRQChannel = UART4_IRQn;
  	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority=0;
  	NVIC_InitStructure.NVIC_IRQChannelSubPriority =0;              
  	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;  
  	NVIC_Init(&NVIC_InitStructure);
	
	/* FIX: 涓婁綅鏈烘姤鏂囧浐瀹?2瀛楄妭锛屾帴鏀朵氦缁橠MA瀹屾垚锛岄伩鍏嶆瘡涓瓧鑺傞兘閲嶇疆DMA璁℃暟銆?*/
	USART_ITConfig(UART4, USART_IT_RXNE, DISABLE); 
	
	DriveUartBuffClearInit(Uart4RxBuf,UART4_RX_BUF_MAX);			
	DriveUartBuffClearInit(Uart4TxBuf,UART4_TX_BUF_MAX);
	
	DMA_DeInit(DMA1_Stream2);	 
    /* 閰嶇疆 DMA Stream */    
  	DMA_InitStructure.DMA_Channel             = DMA_Channel_4;               /* 閰嶇疆DMA閫氶亾4 */
  	DMA_InitStructure.DMA_PeripheralBaseAddr  = (uint32_t)(&(UART4->DR));    /* 婧?*/
  	DMA_InitStructure.DMA_Memory0BaseAddr     = (uint32_t)Uart4RxBuf;        /* 鐩殑 */
  	DMA_InitStructure.DMA_DIR                 = DMA_DIR_PeripheralToMemory;    /* 鏂瑰悜 */
  	DMA_InitStructure.DMA_BufferSize          = UART4_RX_BUF_MAX;                    /* 闀垮害 */                  
  	DMA_InitStructure.DMA_PeripheralInc       = DMA_PeripheralInc_Disable;    /* 澶栬鍦板潃鏄惁鑷 */
  	DMA_InitStructure.DMA_MemoryInc           = DMA_MemoryInc_Enable;         /* 鍐呭瓨鍦板潃鏄惁鑷 */
  	DMA_InitStructure.DMA_PeripheralDataSize  = DMA_PeripheralDataSize_Byte;  /* 鐩殑鏁版嵁甯﹀ */
  	DMA_InitStructure.DMA_MemoryDataSize      = DMA_MemoryDataSize_Byte;      /* 婧愭暟鎹搴?*/
  	DMA_InitStructure.DMA_Mode                = DMA_Mode_Normal;              /* 鍗曟浼犺緭妯″紡/寰幆浼犺緭妯″紡 */
  	DMA_InitStructure.DMA_Priority            = DMA_Priority_Medium;        /* DMA浼樺厛绾?*/
  	DMA_InitStructure.DMA_FIFOMode            = DMA_FIFOMode_Disable;          /* FIFO妯″紡/鐩存帴妯″紡 */
  	DMA_InitStructure.DMA_FIFOThreshold       = DMA_FIFOThreshold_HalfFull;   /* FIFO澶у皬 */
  	DMA_InitStructure.DMA_MemoryBurst         = DMA_MemoryBurst_Single;       /* 鍗曟浼犺緭 */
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
  /* 2.閰嶇疆浣跨敤DMA鍙戦€佹暟鎹?*/
  DMA_InitStructure.DMA_Channel             = DMA_Channel_4;               /* 閰嶇疆DMA閫氶亾 */
  DMA_InitStructure.DMA_PeripheralBaseAddr  = (uint32_t)(&(UART4->DR));   /* 鐩殑 */
  DMA_InitStructure.DMA_Memory0BaseAddr     = (uint32_t)Uart4TxBuf;             /* 婧?*/
  DMA_InitStructure.DMA_DIR                 = DMA_DIR_MemoryToPeripheral;    /* 鏂瑰悜 */
  DMA_InitStructure.DMA_BufferSize          = UART4_TX_BUF_MAX;                    /* 闀垮害 */                  
  DMA_InitStructure.DMA_PeripheralInc       = DMA_PeripheralInc_Disable;    /* 澶栬鍦板潃鏄惁鑷 */
  DMA_InitStructure.DMA_MemoryInc           = DMA_MemoryInc_Enable;         /* 鍐呭瓨鍦板潃鏄惁鑷 */
  DMA_InitStructure.DMA_PeripheralDataSize  = DMA_MemoryDataSize_Byte;      /* 鐩殑鏁版嵁甯﹀ */
  DMA_InitStructure.DMA_MemoryDataSize      = DMA_MemoryDataSize_Byte;      /* 婧愭暟鎹搴?*/
  DMA_InitStructure.DMA_Mode                = DMA_Mode_Normal;              /* 鍗曟浼犺緭妯″紡/寰幆浼犺緭妯″紡 */
  DMA_InitStructure.DMA_Priority            = DMA_Priority_High;             /* DMA浼樺厛绾?*/
  DMA_InitStructure.DMA_FIFOMode            = DMA_FIFOMode_Disable;          /* FIFO妯″紡/鐩存帴妯″紡 */
  DMA_InitStructure.DMA_FIFOThreshold       = DMA_FIFOThreshold_HalfFull; /* FIFO澶у皬 */
  DMA_InitStructure.DMA_MemoryBurst         = DMA_MemoryBurst_Single;       /* 鍗曟浼犺緭 */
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
 
	DMA_Cmd(DMA_Streamx, DISABLE);                      //鍏抽棴DMA浼犺緭
	
	while (DMA_GetCmdStatus(DMA_Streamx) != DISABLE)	//1234560
	{
		;
	}	//纭繚DMA鍙互琚缃?
	
	SendingFlagUart = USART_DMA_USING;

	DMA_SetCurrDataCounter(DMA_Streamx,dataLen);          //鏁版嵁浼犺緭閲?
 
	DMA_Cmd(DMA_Streamx, ENABLE);                      //寮€鍚疍MA浼犺緭 		
}

/***************涓插彛6鍙戦€佸嚱鏁?************************/
void Uart4_SendData(void)
{
	  if((sendUpperOrder != UsartTxQueueOrder) && (SendingFlagUart == USART_DMA_IDLE)) 
		{
			Uart4TxLen = UsartUpperTxBuf[sendUpperOrder].uartQueueLen;
			memcpy(Uart4TxBuf, UsartUpperTxBuf[sendUpperOrder].uartQueueBuf, Uart4TxLen);		
			DmaSendDataProc(DMA1_Stream4, Uart4TxLen);
			sendUpperOrder++;
			if(sendUpperOrder >= UART_UPPER_QUEUE_MAX)
			{
				sendUpperOrder = 0;
			}
		}		
}

//鍙戦€佹暟鎹?
void  UartSendData(u8 *sendData,u16 len)
{		
	u8 nextOrder = (uint8_t)((UsartTxQueueOrder + 1U) % UART_UPPER_QUEUE_MAX);

	if((len == 0U) || (len > UART_QUEUE_BUF_MAX) || (nextOrder == sendUpperOrder))
	{
		return;
	}

	memcpy(UsartUpperTxBuf[UsartTxQueueOrder].uartQueueBuf,sendData,len);
	UsartUpperTxBuf[UsartTxQueueOrder].uartQueueLen = len;
	UsartUpperTxBuf[UsartTxQueueOrder].uartQueueCmdFlag = kUART_QUEUE_FLAG;
	UsartTxQueueOrder = nextOrder;
}


u16 DriveUsartGetRecvData( u8 *rxbyte, u16 rxlenmax)
{
    u16 len = 0;

		len = rxlenmax;
		memcpy(rxbyte, Uart4RxBuf, len);//鍙兘瀛樺湪璧勬簮娴垂
		Uart4RxNum = 0;
		DMA_SetCurrDataCounter(DMA1_Stream2, UART4_RX_BUF_MAX);
			
    return len;
}

static void HandleUpperFrame(const uint8_t *frame)
{
	uint16_t pointer,indicator,j;
	uint8_t dataLen;
	uint32_t Crc32;

	MarkUpperFrameAlive();

	switch(frame[3])
	{
		case 0x03:
		{
			pointer = frame[4];
			dataLen = frame[5];
			if((dataLen == 0U) ||
			   (pointer >= sizeof(usSRegHoldBuf)) ||
			   (dataLen > (sizeof(usSRegHoldBuf) - pointer)) ||
			   ((uint16_t)dataLen > (SEN_BUFF_SIZE - 11U)))
			{
				return;
			}

			RegSentBuf[0] = 0xFF;
			RegSentBuf[1] = 0xAA;
			RegSentBuf[2] = 0x00;
			RegSentBuf[3] = 0x03;
			RegSentBuf[4] = dataLen;
			indicator = 5;
			for(j=0;j<dataLen;j++)
			{
				RegSentBuf[indicator++] = usSRegHoldBuf[pointer++];
			}
			Crc32 = PY_CRC_32_M(RegSentBuf,(uint32_t)(dataLen + 5U));
			RegSentBuf[dataLen + 5U] = (Crc32>>24)&0xFF;
			RegSentBuf[dataLen + 6U] = (Crc32>>16)&0xFF;
			RegSentBuf[dataLen + 7U] = (Crc32>>8)&0xFF;
			RegSentBuf[dataLen + 8U] = Crc32&0xFF;
			RegSentBuf[dataLen + 9U] = 0x0D;
			RegSentBuf[dataLen + 10U] = 0x0A;
			UartSendData(RegSentBuf,(uint16_t)(dataLen + 11U));
		}break;
		case 0x06:
		{
			pointer = frame[4];
			if(pointer >= sizeof(usSRegHoldBuf))
			{
				return;
			}

			usSRegHoldBuf[frame[4]] = frame[5];
			HandleUpperWriteSideEffects(frame[4], frame[5]);

			RegSentBuf[0] = 0xFF;
			RegSentBuf[1] = 0xAA;
			RegSentBuf[2] = 0x00;
			RegSentBuf[3] = 0x06;
			RegSentBuf[4] = frame[4];
			RegSentBuf[5] = frame[5];
			Crc32 = PY_CRC_32_M(RegSentBuf,6);
			RegSentBuf[6] = (Crc32>>24)&0xFF;
			RegSentBuf[7] = (Crc32>>16)&0xFF;
			RegSentBuf[8] = (Crc32>>8)&0xFF;
			RegSentBuf[9] = Crc32&0xFF;
			RegSentBuf[10] = 0x0D;
			RegSentBuf[11] = 0x0A;
			UartSendData(RegSentBuf,12);
		}break;
		default:
			break;
	}
}

//鎺ユ敹鏁版嵁澶勭悊
//浠庢帴鏀堕槦鍒椾腑鎻愬彇涓婁綅鏈哄彂閫佺殑鎸囦护锛岃В鏋愭寚浠ょ被鍨嬶紙濡傝鍙?/ 鍐欏叆鎸囦护锛夛紝鐢熸垚瀵瑰簲鐨勫搷搴旀暟鎹苟鍥炲彂缁欎笂浣嶆満
void ComUpperRxDataHandle(void)
{
	uint16_t rxLen;
	uint16_t headerOffset;

	if(UsartRxQueueOrder != rxUpperOrder)//鎺ュ彈涓€鍖呮暟鎹腑鏂爣蹇椾綅
	{
		rxLen = UsartUpperRxBuf[rxUpperOrder].uartQueueLen;
		memcpy(ComUpperRxDataBufRcv,UsartUpperRxBuf[rxUpperOrder].uartQueueBuf,rxLen);
		memset(UsartUpperRxBuf[rxUpperOrder].uartQueueBuf, 0, rxLen);
		UsartUpperRxBuf[rxUpperOrder].uartQueueLen = 0;
		UsartUpperRxBuf[rxUpperOrder].uartQueueCmdFlag = kUART_QUEUE_IDLE;
		rxUpperOrder++;
		if(rxUpperOrder >= UART_UPPER_QUEUE_MAX)
		{
			rxUpperOrder = 0;
		}

		if((rxLen == 0U) || (rxLen > UART_QUEUE_BUF_MAX))
		{
			return;
		}

		if((gUpperRxStreamLen + rxLen) > sizeof(gUpperRxStreamBuf))
		{
			gUpperRxStreamLen = 0U;
		}

		memcpy(&gUpperRxStreamBuf[gUpperRxStreamLen], ComUpperRxDataBufRcv, rxLen);
		gUpperRxStreamLen = (uint16_t)(gUpperRxStreamLen + rxLen);

		while(gUpperRxStreamLen >= 3U)
		{
			for(headerOffset = 0U; (headerOffset + 2U) < gUpperRxStreamLen; headerOffset++)
			{
				if((gUpperRxStreamBuf[headerOffset] == UART4_FRAME_HEADER0) &&
				   (gUpperRxStreamBuf[headerOffset + 1U] == UART4_FRAME_HEADER1) &&
				   (gUpperRxStreamBuf[headerOffset + 2U] == UART4_FRAME_HEADER2))
				{
					break;
				}
			}

			if((headerOffset + 2U) >= gUpperRxStreamLen)
			{
				if(gUpperRxStreamLen > 2U)
				{
					memmove(gUpperRxStreamBuf, &gUpperRxStreamBuf[gUpperRxStreamLen - 2U], 2U);
					gUpperRxStreamLen = 2U;
				}
				break;
			}

			if(headerOffset != 0U)
			{
				memmove(gUpperRxStreamBuf, &gUpperRxStreamBuf[headerOffset], gUpperRxStreamLen - headerOffset);
				gUpperRxStreamLen = (uint16_t)(gUpperRxStreamLen - headerOffset);
			}

			if(gUpperRxStreamLen < UART4_FRAME_FIXED_LEN)
			{
				break;
			}

			if(UpperFrameValid(gUpperRxStreamBuf, UART4_FRAME_FIXED_LEN) != FALSE)
			{
				HandleUpperFrame(gUpperRxStreamBuf);
				memmove(gUpperRxStreamBuf,
				        &gUpperRxStreamBuf[UART4_FRAME_FIXED_LEN],
				        gUpperRxStreamLen - UART4_FRAME_FIXED_LEN);
				gUpperRxStreamLen = (uint16_t)(gUpperRxStreamLen - UART4_FRAME_FIXED_LEN);
			}
			else
			{
				memmove(gUpperRxStreamBuf, &gUpperRxStreamBuf[1], gUpperRxStreamLen - 1U);
				gUpperRxStreamLen--;
			}
		}
	}
}

 //涓插彛6鎺ユ敹瀹屾垚涓柇(涓€鑸笉浼氳繘鍏ユ涓柇锛岄櫎闈濪MA缂撳瓨鍖烘弧锛屾帴鏀跺埌鐨勬暟鎹湪涓插彛绌洪棽涓柇閲岄潰澶勭悊)


/***************               璺熼檧铻轰华閫氫俊閮ㄥ垎               ***************/
/* ------------------------------- Defines ---------------------------------*/
/* USART6 configuration */
void USART6_Configuration(uint32_t ulBaudRate)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;
    USART_ClockInitTypeDef USART_ClockInitStruct;
    NVIC_InitTypeDef NVIC_InitStructure;
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART6, ENABLE);
    /* FIX: reset USART6 before reconfiguration to avoid stale state. */
    USART_DeInit(USART6);
    USART_StructInit(&USART_InitStructure);
    USART_ClockStructInit(&USART_ClockInitStruct);
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6;
    GPIO_Init(GPIOC, &GPIO_InitStructure);
    GPIO_PinAFConfig(GPIOC, GPIO_PinSource6, GPIO_AF_USART6);
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_7;
    GPIO_Init(GPIOC, &GPIO_InitStructure);
    GPIO_PinAFConfig(GPIOC, GPIO_PinSource7, GPIO_AF_USART6);
    USART_ClockInit(USART6, &USART_ClockInitStruct);
    USART_InitStructure.USART_BaudRate = ulBaudRate;
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits = USART_StopBits_1;
    USART_InitStructure.USART_Parity = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(USART6, &USART_InitStructure);
    NVIC_InitStructure.NVIC_IRQChannel = USART6_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
    USART_ITConfig(USART6, USART_IT_IDLE, ENABLE);
    (void)USART6->SR;
    (void)USART6->DR;
    MYDMA_Config(DMA2_Stream1, DMA_Channel_5, (u32)&USART6->DR, (u32)Usart6RxBuf, USART6_RX_BUF_MAX);
    USART_DMACmd(USART6, USART_DMAReq_Rx, ENABLE);
    USART_Cmd(USART6, ENABLE);
    MYDMA_Enable(DMA2_Stream1, USART6_RX_BUF_MAX);
    gUart6Enabled = 1U;
    gUart6Online = 0U;
    gLastUart6FrameTick = gPeriodicTaskTicks50ms;
}
// USART3 RS485 send
// send_buff: data buffer, length: byte count
void RS485_Motor_Send(unsigned char *send_buff,unsigned int length)
{
    unsigned int i = 0;
    if(length == 0U)
    {
        return;
    }
    RS485_ResetChannel();
    gLastRs485WriteTick = gPeriodicTaskTicks50ms;
    delay(1050);
    USART_ClearFlag(USART3, USART_FLAG_TC);
    for(i = 0; i < length; i++)
    {
        USART_SendData(USART3, send_buff[i]);
        while(USART_GetFlagStatus(USART3, USART_FLAG_TC) == RESET);
    }
    delay(1050);
    RS485_RX_EN;
}
eMBMasterReqErrCode ReqReadHoldingRegister( UCHAR ucSndAddr, USHORT usRegAddr, USHORT usNRegs )
{
		UCHAR ModbusDataLong;//瀛樺偍鍙戦€佸抚鐨勬暟鎹暱搴?
		USHORT  ucMBFrameCRC;//瀛樺偍鍙戦€佸抚鐨勬牎楠岀爜
    eMBMasterReqErrCode    eErrStatus = MB_MRE_NO_ERR;
	//浠庢満鍦板潃瓒呭嚭浠庡強鏁伴噺闄愬埗锛岃繑鍥濵B_MRE_ILL_ARG锛岄潪娉曟寚浠?
	//
    if ( ucSndAddr > MB_MASTER_TOTAL_SLAVE_NUM ) eErrStatus = MB_MRE_ILL_ARG;
    else
    {
    		//甯ф€婚暱搴﹀浐瀹氫负 8 瀛楄妭锛圡odbus 0x03 鍔熻兘鐮佺殑璇锋眰甯ч暱搴︽槸鍥哄畾鐨勶級
			ucMBFrame[MB_PDU_ADDR_OFF]                = ucSndAddr;
			ucMBFrame[MB_PDU_FUNC_OFF]                = MB_FUNC_READ_HOLDING_REGISTER;//03涓绘満璇讳粠鏈哄姛鑳界爜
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
    uint8_t frameLen;
    if(RS485_rec_counter == 0U)
    {
        return;
    }
    frameLen = GetRs485ExpectedFrameLen(RS485_buff, RS485_rec_counter);
    if(frameLen == 0U)
    {
        if(RS485_rec_counter >= 2U)
        {
            ClearRs485Frame();
        }
        return;
    }
    if(RS485_rec_counter < frameLen)
    {
        return;
    }
    if(Rs485FrameCrcOk(RS485_buff, frameLen) == FALSE)
    {
        ABNormal = 0x02;
        if(gPendingRs485ReadState != 0U)
        {
            UpdateDownstreamLinkState(gPendingRs485ReadState, FALSE);
            gPendingRs485ReadState = 0U;
        }
        ClearRs485Frame();
        RS485_TX_EN;
        return;
    }
    if((RS485_buff[1] & MB_EXCEPTION_MASK) != 0U)
    {
        ABNormal = RS485_buff[2];
        CMSentState = 0U;
        if(gPendingRs485ReadState != 0U)
        {
            UpdateDownstreamLinkState(gPendingRs485ReadState, FALSE);
            gPendingRs485ReadState = 0U;
        }
        ClearRs485Frame();
        RS485_TX_EN;
        ToggleLED(LED2);
        return;
    }
    ABNormal = 0U;
    gRs485WriteTimeout = 0U;
    if(RS485_buff[1] == MB_FUNC_READ_HOLDING_REGISTER)
    {
        if((frameLen != MB_READ_RESP_LEN) || (RS485_buff[2] != 0x02))
        {
            if(gPendingRs485ReadState != 0U)
            {
                UpdateDownstreamLinkState(gPendingRs485ReadState, FALSE);
                gPendingRs485ReadState = 0U;
            }
            ClearRs485Frame();
            RS485_TX_EN;
            return;
        }
        if(gPendingRs485ReadState != 0U)
        {
            UpdateDownstreamLinkState(gPendingRs485ReadState, TRUE);
            gPendingRs485ReadState = 0U;
        }
        switch(SentState)
        {
            case 0x01:
            {
                usSRegHoldBuf[BEDHydraulicRPM] = RS485_buff[3];
                usSRegHoldBuf[BEDHydraulicRPM + 1] = RS485_buff[4];
                RecState = 1;
            }break;
            case 0x02:
            {
                usSRegHoldBuf[BEDYeYCurrent] = RS485_buff[3];
                usSRegHoldBuf[BEDYeYCurrent + 1] = RS485_buff[4];
                RecState = 2;
            }break;
            case 0x03:
            {
                usSRegHoldBuf[BEDFZZCurSPD] = RS485_buff[3];
                usSRegHoldBuf[BEDFZZCurSPD + 1] = RS485_buff[4];
                RecState = 3;
            }break;
            case 0x04:
            {
                usSRegHoldBuf[BEDFZZCurrent] = RS485_buff[3];
                usSRegHoldBuf[BEDFZZCurrent + 1] = RS485_buff[4];
                RecState = 4;
            }break;
            case 0x05:
            {
                usSRegHoldBuf[BEDFZZErrAlarm] = RS485_buff[3];
                usSRegHoldBuf[BEDFZZErrAlarm + 1] = RS485_buff[4];
                RecState = 5;
            }break;
            case 0x06:
            {
                usSRegHoldBuf[BEDZZZCurSPD] = RS485_buff[3];
                usSRegHoldBuf[BEDZZZCurSPD + 1] = RS485_buff[4];
                RecState = 6;
            }break;
            case 0x07:
            {
                if((RS485_buff[3] != 0U) || (RS485_buff[4] != 0U))
                {
                    usSRegHoldBuf[ArmDragKEYSTATE] = 0x00;
                    usSRegHoldBuf[ArmDragKEYSTATE + 1] = 0xFF;
                }
                else
                {
                    usSRegHoldBuf[ArmDragKEYSTATE] = 0x00;
                    usSRegHoldBuf[ArmDragKEYSTATE + 1] = 0x00;
                }
                RecState = 7;
            }break;
            case 0x0D:
            {
                usSRegHoldBuf[BEDZZZCurrent] = RS485_buff[3];
                usSRegHoldBuf[BEDZZZCurrent + 1] = RS485_buff[4];
                RecState = 0x0D;
            }break;
            default:
                break;
        }
    }
    else if(RS485_buff[1] == MB_FUNC_WRITE_REGISTER)
    {
        if(frameLen != MB_WRITE_RESP_LEN)
        {
            ClearRs485Frame();
            RS485_TX_EN;
            return;
        }
        switch(SentState)
        {
            case 0x08:
            {
                usSRegHoldBuf[RecYeYSetSPD] = RS485_buff[4];
                usSRegHoldBuf[RecYeYSetSPD + 1] = RS485_buff[5];
                RecState = 0x08;
            }break;
            case 0x09:
            {
                usSRegHoldBuf[RecZzzSetSPD] = RS485_buff[4];
                usSRegHoldBuf[RecZzzSetSPD + 1] = RS485_buff[5];
                RecState = 0x09;
            }break;
            case 0x0A:
            {
                usSRegHoldBuf[RecFzzSetSPD] = RS485_buff[4];
                usSRegHoldBuf[RecFzzSetSPD + 1] = RS485_buff[5];
                RecState = 0x0A;
            }break;
            case 0x0B:
            {
                usSRegHoldBuf[RecPedSetSPD] = RS485_buff[4];
                usSRegHoldBuf[RecPedSetSPD + 1] = RS485_buff[5];
                RecState = 0x0B;
            }break;
            case 0x0C:
            {
                usSRegHoldBuf[RecHreSetSPD] = RS485_buff[4];
                usSRegHoldBuf[RecHreSetSPD + 1] = RS485_buff[5];
                RecState = 0x0C;
            }break;
            default:
                break;
        }
        CMSentState = 0U;
    }
    else
    {
        ABNormal = RS485_buff[2];
    }
    ClearRs485Frame();
    RS485_TX_EN;
    ToggleLED(LED2);
}
void USART3_IRQHandler(void)  
{
	USART_ClearFlag(USART3,USART_FLAG_TC);
	if((USART3->SR & (USART_SR_ORE | USART_SR_NE | USART_SR_FE | USART_SR_PE)) != 0U)
	{
		(void)USART3->SR;
		(void)USART3->DR;
	}
	if(USART_GetITStatus(USART3, USART_IT_RXNE) != RESET)//鎺ユ敹鍒颁簡鏁版嵁
	{	
			USART_ClearITPendingBit(USART3, USART_IT_RXNE);						
		if (RS485_rec_counter < RS485_REC_BUFF_SIZE)         /* 缂撳啿鍖烘湭婊?*/
      	{
         	 RS485_buff[RS485_rec_counter] = USART_ReceiveData(USART3);
			 if(((RS485_rec_counter == 0)&&((RS485_buff[RS485_rec_counter]>0x05)||(RS485_buff[RS485_rec_counter]<0x01))))
			 {
			 	ClearRs485Frame();
			 	return;
			 }
			else RS485_rec_counter++;              /* 鎺ユ敹鏁版嵁澧炲姞1 */                               
      	}
		else ClearRs485Frame();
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

 //涓插彛4鎺ユ敹瀹屾垚涓柇
void DMA1_Stream2_IRQHandler(void)
{
    if(DMA_GetFlagStatus(DMA1_Stream2, DMA_FLAG_TCIF2) != RESET)
    {
        u8 nextOrder;
        DMA_ClearITPendingBit(DMA1_Stream2, DMA_IT_TCIF2);
        RS_485_TX_EN();
        DMA_Cmd(DMA1_Stream2, DISABLE);
        Uart4RxNum = UART4_RX_BUF_MAX - DMA_GetCurrDataCounter(DMA1_Stream2);
        if((Uart4RxNum == 0U) || (Uart4RxNum > UART_QUEUE_BUF_MAX))
        {
            DMA_ClearFlag(DMA1_Stream2, DMA_FLAG_TCIF2 | DMA_FLAG_FEIF2 | DMA_FLAG_DMEIF2 | DMA_FLAG_TEIF2 | DMA_FLAG_HTIF2);
            DMA_Cmd(DMA1_Stream2, ENABLE);
            return;
        }
        nextOrder = (uint8_t)((UsartRxQueueOrder + 1U) % UART_UPPER_QUEUE_MAX);
        if(nextOrder == rxUpperOrder)
        {
            rxUpperOrder = (uint8_t)((rxUpperOrder + 1U) % UART_UPPER_QUEUE_MAX);
        }
        UsartUpperRxBuf[UsartRxQueueOrder].uartQueueLen = Uart4RxNum;
        DriveUsartGetRecvData(UsartUpperRxBuf[UsartRxQueueOrder].uartQueueBuf, Uart4RxNum);
        UsartUpperRxBuf[UsartRxQueueOrder].uartQueueCmdFlag = kUART_QUEUE_FLAG;
        UsartRxQueueOrder = nextOrder;
        ComUpperRxDataHandle();
        DMA_ClearFlag(DMA1_Stream2, DMA_FLAG_TCIF2 | DMA_FLAG_FEIF2 | DMA_FLAG_DMEIF2 | DMA_FLAG_TEIF2 | DMA_FLAG_HTIF2);
        DMA_Cmd(DMA1_Stream2, ENABLE);
        Uart4_SendData();
    }
}
void DMA1_Stream4_IRQHandler(void)
{
	//娓呴櫎鏍囧織
	if(DMA_GetFlagStatus(DMA1_Stream4,DMA_FLAG_TCIF4)!=RESET)//绛夊緟DMA1_Steam3浼犺緭瀹屾垚
	{ 
		DMA_Cmd(DMA1_Stream4, DISABLE); //鍏抽棴DMA,闃叉澶勭悊鏈熼棿鏈夋暟鎹?
		SendingFlagUart = USART_DMA_IDLE;
		DMA_ClearFlag(DMA1_Stream4,DMA_FLAG_TCIF4);//娓呴櫎DMA2_Steam7浼犺緭瀹屾垚鏍囧織		
	}
	while(!USART_GetFlagStatus(UART4, USART_FLAG_TC));
	delay(1050);
	RS_485_RX_EN();
	ToggleLED(LED3);
}
//涓婁綅鏈烘帴鏀朵腑鏂?
void UART4_IRQHandler(void)
{	
	/* FIX: UART4鍥哄畾闀垮害鎶ユ枃鐢盌MA鎺ユ敹瀹屾垚涓柇缁熶竴澶勭悊锛岃繖閲屼笉鍐嶉噸缃瓺MA璁℃暟銆?*/
	if((UART4->SR & (USART_SR_ORE | USART_SR_NE | USART_SR_FE | USART_SR_PE)) != 0U)
	{
		(void)UART4->SR;
		(void)UART4->DR;
	}
	if (USART_GetITStatus(UART4, USART_IT_RXNE)==SET)
	{
		(void)UART4->DR;
		USART_ClearITPendingBit(UART4, USART_IT_RXNE);
	} 
}

uint8_t data[64]={0};
static double mul = 180/32768.0;
static float Roll,Pitch;
int16_t BED_XANGLE,BED_YANGLE;

void USART6_IRQHandler(void)
{
    uint8_t frameOffset = 0;
    uint16_t frameLen = 0;
    if(USART_GetITStatus(USART6, USART_IT_IDLE) != RESET)
    {
        USART_ReceiveData(USART6);
        DMA_Cmd(DMA2_Stream1, DISABLE);
        Usart6RxNum = USART6_RX_BUF_MAX - DMA_GetCurrDataCounter(DMA2_Stream1);
        frameLen = Usart6RxNum;
        if(frameLen > sizeof(data))
        {
            frameLen = sizeof(data);
        }
        memcpy(data, Usart6RxBuf, frameLen);
        Usart6RxNum = 0;
        while((frameOffset + 1U) < frameLen)
        {
            if((data[frameOffset] == 0x55) && (data[frameOffset + 1U] == 0x53))
            {
                break;
            }
            frameOffset++;
        }
        if((frameOffset + 5U) < frameLen && (data[frameOffset + 1U] == 0x53))
        {
            Roll = -(short)(data[frameOffset + 3U] << 8 | data[frameOffset + 2U]);
            Roll = Roll * mul;
            Pitch = (short)(data[frameOffset + 5U] << 8 | data[frameOffset + 4U]);
            Pitch = Pitch * mul;
            BED_XANGLE = (short)(Roll * 10);
            BED_YANGLE = (short)(Pitch * 10);
            usSRegHoldBuf[BEDCurrentXAngle] = (BED_XANGLE >> 8);
            usSRegHoldBuf[BEDCurrentXAngle + 1] = (BED_XANGLE & 0xFF);
            usSRegHoldBuf[BEDCurrentYAngle] = (BED_YANGLE >> 8);
            usSRegHoldBuf[BEDCurrentYAngle + 1] = (BED_YANGLE & 0xFF);
            gLastUart6FrameTick = gPeriodicTaskTicks50ms;
            gUart6Online = 1U;
            memset(data, 0, sizeof(data));
        }
        USART_ClearITPendingBit(USART6, USART_IT_IDLE);
        MYDMA_Enable(DMA2_Stream1, USART6_RX_BUF_MAX);
    }
}
