
#include "main.h"

#define ADC_FilterNum 10
#define ADC_ChannelNum 1
#define AD_CH1 0

typedef struct
{
    u16 ADC_RawData[ADC_FilterNum];
    u32 ADC_Sum;
}_ADC;
static _ADC ADC_Data[ADC_ChannelNum];

static rt_timer_t OS_TMR_AD;

static void ADC_Convert(void *ptmr)
{
    s32 temp = 0;
    u16 tempdata = 0;

	ptmr = ptmr;

	if(ADC_GetFlagStatus(ADC1,ADC_FLAG_EOC) == SET)
    {
        //关中断
        rt_enter_critical();
        //取出数据如队列
        tempdata = ADC_GetConversionValue(ADC1);
        
        //进行滑动滤波
        u8 array_last = ADC_FilterNum-1;
        
        for(u8 i=0;i<ADC_ChannelNum;i++)
        {
            ADC_Data[i].ADC_Sum -= ADC_Data[i].ADC_RawData[0];
            for(u8 j=0;j<array_last;j++)
            {
                ADC_Data[i].ADC_RawData[j] = ADC_Data[i].ADC_RawData[j+1];
            }
            ADC_Data[i].ADC_RawData[array_last] = tempdata;
            ADC_Data[i].ADC_Sum += ADC_Data[i].ADC_RawData[array_last];

            //把滤波得到的数据打印出来
            temp = (ADC_Data[i].ADC_Sum)/ADC_FilterNum;
            WriteHoldingBuf(REG_AI4,(u16)((temp*0.16113281)+0.5));      //转换成mm
            WriteHoldingBuf(REG_BED_CUR_HEIGHT,GetHoldingBuf(REG_AI4) + GetHoldingBuf(REG_BED_HEIGH_BASE));
            LOG_I("AD:%06d\r",GetHoldingBuf(REG_AI4));
        }

        //清标志位
        ADC_ClearFlag(ADC1,ADC_FLAG_EOC);
        
        //启动一次转换
        ADC_SoftwareStartConv(ADC1);

        //开中断
        rt_exit_critical();
    }
    else if((ADC1->CR2 & ADC_CR2_ADON) == DISABLE)       //如果是第一次  ADC没有使能  那么首先使能ADC  启动ADC转换
    {
        /* Enable ADC1 **************************************************************/
        ADC_Cmd(ADC1, ENABLE);
        
        /* Start ADC1 Software Conversion */
        ADC_SoftwareStartConv(ADC1);
    }
}