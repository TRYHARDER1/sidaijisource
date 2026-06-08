
#ifndef  _USART_H_
#define  _USART_H_

#define PCCrcLen  18
#define PCDataLen  24

#define RS485_REC_BUFF_SIZE				50
#define SEN_BUFF_SIZE             100

#define MB_FUNC_READ_HOLDING_REGISTER      3
#define MB_FUNC_WRITE_REGISTER             6

#define MB_MASTER_TOTAL_SLAVE_NUM               ( 5 )

#define MB_PDU_SIZE_MIN     2   /*!< Function Code And Addr */
#define MB_PDU_ADDR_OFF     0
#define MB_PDU_FUNC_OFF     1   /*!< Offset of function code in PDU. */
#define MB_PDU_DATA_OFF     2 
#define MB_PDU_REQ_READ_ADDR_OFF                ( MB_PDU_DATA_OFF + 0 )
#define MB_PDU_REQ_READ_REGCNT_OFF              ( MB_PDU_DATA_OFF + 2 )
#define MB_PDU_REQ_READ_MBCRC_OFF               ( MB_PDU_DATA_OFF + 4 )
#define MB_PDU_REQ_READ_SIZE                    ( 4 )
#define MB_PDU_REQ_READ_CRC_SIZE                ( 2 )

typedef unsigned char UCHAR;
typedef char    CHAR;

typedef uint16_t USHORT;
typedef int16_t SHORT;

typedef uint32_t ULONG;
typedef int32_t LONG;

#ifndef TRUE
#define TRUE            1
#endif

#ifndef FALSE
#define FALSE           0
#endif

//定义数据存储位置定义
typedef enum
{
		
		BEDRunControl=0x10,
		BEDZZZControl,
		BEDFZZControl,
		BEDPedalOrder,
		BEDHeadrestOrder,
		BEDEmergency,
		BEDUpPWM,                            //床上升PWM
    	BEDDownPWM,                          //床下降PWM
		BEDHeadUpPWM,                        //床头升方向PWM值
    	BEDTailUpPWM,                        //床尾升方向PWM值
    	BEDLeftLowPWM,                       //床左倾方向PWM值
    	BEDRightLowPWM, 											//床右倾方向PWM值
		  
    	BEDZZZCurrent = 0x20,
		BEDFZZCurrent = 0x22,
		BEDYeYCurrent = 0x24,
		BEDHydraulicRPM  = 0x26,
		BEDHydraulicErr  = 0x28,
		BEDMachineLink  = 0x2A,
		BEDCurrentXAngle = 0x2C,
		BEDCurrentYAngle = 0x2E,
		BEDHeightOriginal = 0x30,
		BEDHardwareEmerge = 0x32,
		BEDHeadPedalState = 0x34,		
		ArmDragKEYSTATE = 0x36,
		BEDFZZErrAlarm = 0x38,
		ProgramVersion0 = 0x3A,
		ProgramVersion1 = 0x3C,
		
		
		RecYeYSetSPD=0x60,
		RecZzzSetSPD=0x62,
		RecFzzSetSPD=0x64,
		RecPedSetSPD=0x66,
		RecHreSetSPD=0x68,
		BEDZZZCurSPD=0x6A,
		BEDFZZCurSPD=0x6C,
		
}_EEPROM_MAP;

extern uint8_t usSRegHoldBuf[255];
extern unsigned char RS485_buff[RS485_REC_BUFF_SIZE	] ;//用于接收数据
extern unsigned int RS485_rec_counter ;//用于RS485接收计数
extern unsigned char RS485_sentbuff[8];
extern int16_t BED_XANGLE,BED_YANGLE;

void DMA_Use_UART4_Rx_Init(void);
void DMA_Use_UART4_Tx_Init(void);
void USART3_Configuration(uint32_t ulBaudRate);
void UART4_Configuration(uint32_t ulBaudRate);
void USART6_Configuration(uint32_t ulBaudRate);
extern void RS485_Motor_Send(unsigned char *send_buff,unsigned int length);
extern void RS485_ResetChannel(void);
extern void CancelPendingRs485Read(void);
extern void UpdateDownstreamLinkState(uint8_t sentState, uint8_t online);
extern void rs485_receive_data(void);
extern eMBMasterReqErrCode ReqReadHoldingRegister( UCHAR ucSndAddr, USHORT usRegAddr, USHORT usNRegs );
extern uint32_t PY_CRC_32_M(uint8_t *di, uint32_t len);


#endif
