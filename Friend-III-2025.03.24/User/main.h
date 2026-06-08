#ifndef _MAIN_H_
#define _MAIN_H_

#include "stm32f4xx.h"
#include "LED.H"
#include "time.H"
#include "timer.H"
#include "USART.H"
#include "string.h"

extern unsigned char version[4];
extern unsigned char InitRedy;
extern volatile uint8_t gPeriodicTaskPending;
extern volatile uint8_t gControlTaskPending;
extern volatile uint8_t gUpperCommValid;
extern volatile uint8_t gUpperCommLost;
extern volatile uint8_t gRs485WriteTimeout;
extern volatile uint8_t gPendingRs485ReadState;
extern volatile uint8_t gUart6Enabled;
extern volatile uint8_t gUart6Online;
extern volatile uint32_t gPeriodicTaskTicks50ms;
extern volatile uint32_t gLastUpperFrameTick;
extern volatile uint32_t gLastRs485WriteTick;
extern volatile uint32_t gLastRs485ReadTick;
extern volatile uint32_t gLastUart6FrameTick;
extern void delay(u32 i);	  

#endif

