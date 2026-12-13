#include "analog_input.h"
#include "analog_input_conf.h"
#include "analog_input_user.h"
#include "utils.h"
#include "basetypes.h"
#include "dig_out.h"

// ************************************************************

#define ADC1_DR_ADDRESS                 ((uint32_t)0x4001204C)
#define ADC2_DR_ADDRESS                 ((uint32_t)0x4001214C)
#define ADC3_DR_ADDRESS     						((uint32_t)0x4001224C)

// ADC_SampleTime_480Cycles
// ADC_SampleTime_56Cycles
// ADC_SampleTime_15Cycles
// ADC_SampleTime_3Cycles
#define _DEFAULT_SAMPLING_TIME   	ADC_SampleTime_56Cycles
#define _SLOW_SAMPLING_TIME   		ADC_SampleTime_480Cycles

// ************************************************************

static void _ADC_config(void)
{
  ADC_CommonInitTypeDef ADC_CommonInitStructure;
  ADC_InitTypeDef ADC_InitStructure;
 
	/* ADC Common Init */
  ADC_CommonInitStructure.ADC_Mode = ADC_Mode_Independent;
  ADC_CommonInitStructure.ADC_Prescaler = ADC_Prescaler_Div2;
  ADC_CommonInitStructure.ADC_DMAAccessMode = ADC_DMAAccessMode_Disabled;
  ADC_CommonInitStructure.ADC_TwoSamplingDelay = /*ADC_TwoSamplingDelay_5Cycles*/ ADC_TwoSamplingDelay_10Cycles;
  ADC_CommonInit(&ADC_CommonInitStructure);

  /* ADC1 */
	ADC_InitStructure.ADC_Resolution = ADC_Resolution_12b;
  ADC_InitStructure.ADC_ScanConvMode = ENABLE; 
  ADC_InitStructure.ADC_ContinuousConvMode = DISABLE; // Conversions Triggered
  ADC_InitStructure.ADC_ExternalTrigConvEdge = ADC_ExternalTrigConvEdge_None;
  ADC_InitStructure.ADC_ExternalTrigConv = 0;
  ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;
  ADC_InitStructure.ADC_NbrOfConversion = 1; // !!!
  ADC_Init(ADC1, &ADC_InitStructure); 

  /* ADC2 */
	ADC_InitStructure.ADC_Resolution = ADC_Resolution_12b;
  ADC_InitStructure.ADC_ScanConvMode = ENABLE; 
  ADC_InitStructure.ADC_ContinuousConvMode = DISABLE; // Conversions Triggered
  ADC_InitStructure.ADC_ExternalTrigConvEdge = ADC_ExternalTrigConvEdge_None;
  ADC_InitStructure.ADC_ExternalTrigConv = 0;
  ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;
  ADC_InitStructure.ADC_NbrOfConversion = 6; // !!!
  ADC_Init(ADC2, &ADC_InitStructure); 
		
  /* ADC3 */
	ADC_InitStructure.ADC_Resolution = ADC_Resolution_12b;
  ADC_InitStructure.ADC_ScanConvMode = ENABLE; 
  ADC_InitStructure.ADC_ContinuousConvMode = DISABLE; // Conversions Triggered
  ADC_InitStructure.ADC_ExternalTrigConvEdge = ADC_ExternalTrigConvEdge_None;
  ADC_InitStructure.ADC_ExternalTrigConv = 0;
  ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;
  ADC_InitStructure.ADC_NbrOfConversion = 1; // !!!
  ADC_Init(ADC3, &ADC_InitStructure); 

  // dma
  ADC_DMACmd(ADC2, ENABLE);
  
  // ADC1
  ADC_RegularChannelConfig(ADC1, ADC_Channel_13, 1, _DEFAULT_SAMPLING_TIME); // PC3  H_FB
	
  // ADC2
  ADC_RegularChannelConfig(ADC2, ADC_Channel_9,  1, _DEFAULT_SAMPLING_TIME); // PB1  MOT1 REV
  ADC_RegularChannelConfig(ADC2, ADC_Channel_8,  2, _DEFAULT_SAMPLING_TIME); // PB0  MOT1 FWD
  ADC_RegularChannelConfig(ADC2, ADC_Channel_15, 3, _DEFAULT_SAMPLING_TIME); // PC5  MOT2 REV
  ADC_RegularChannelConfig(ADC2, ADC_Channel_14, 4, _DEFAULT_SAMPLING_TIME); // PC4  MOT2 FWD
	ADC_RegularChannelConfig(ADC2, ADC_Channel_11, 5, _DEFAULT_SAMPLING_TIME); // PC1  MOT1 ALLEGRO
  ADC_RegularChannelConfig(ADC2, ADC_Channel_10, 6, _DEFAULT_SAMPLING_TIME); // PC0  MOT2 ALLEGRO
  	
	// ADC3
	ADC_RegularChannelConfig(ADC3, ADC_Channel_12, 1, _DEFAULT_SAMPLING_TIME); // PC2  MUX
	
  // ***
  // ***
  // ***

  ADC_DMARequestAfterLastTransferCmd(ADC2, ENABLE);
	
  ADC_Cmd(ADC1, ENABLE);
  ADC_Cmd(ADC2, ENABLE);
  ADC_Cmd(ADC3, ENABLE);
}

__IO uint16_t _ADC1_Converted_Values[_ADC1_BUFFER_SIZE]; 
__IO uint16_t _ADC2_Converted_Values[_ADC2_BUFFER_SIZE]; 
__IO uint16_t _ADC3_Converted_Values[_ADC3_BUFFER_SIZE]; 
 
static void _DMA_config(void)
{
  // cercare: "Table 43. DMA2 request mapping" !!!

  DMA_InitTypeDef DMA_InitStructure;
 
  DMA_InitStructure.DMA_Channel = DMA_Channel_1; 
  DMA_InitStructure.DMA_Memory0BaseAddr = (uint32_t)&_ADC2_Converted_Values[0];
  DMA_InitStructure.DMA_PeripheralBaseAddr = (uint32_t)ADC2_DR_ADDRESS; 
  DMA_InitStructure.DMA_DIR = DMA_DIR_PeripheralToMemory;
  DMA_InitStructure.DMA_BufferSize = _ADC2_BUFFER_SIZE; // Count of 16-bit words
  DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;
  DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable;
  DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_HalfWord;
  DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_HalfWord;
  DMA_InitStructure.DMA_Mode = DMA_Mode_Circular;
  DMA_InitStructure.DMA_Priority = DMA_Priority_High;
  DMA_InitStructure.DMA_FIFOMode = DMA_FIFOMode_Disable; // DMA_FIFOMode_Enable  DMA_FIFOMode_Disable
  DMA_InitStructure.DMA_FIFOThreshold = DMA_FIFOThreshold_HalfFull; // DMA_FIFOThreshold_HalfFull  DMA_FIFOThreshold_Full
  DMA_InitStructure.DMA_MemoryBurst = DMA_MemoryBurst_Single;
  DMA_InitStructure.DMA_PeripheralBurst = DMA_PeripheralBurst_Single;
  DMA_Init(DMA2_Stream2, &DMA_InitStructure);

  DMA_ITConfig(DMA2_Stream2, DMA_IT_TC /*| DMA_IT_HT*/, ENABLE);
   
  DMA_Cmd(DMA2_Stream2, ENABLE);
}

__IO u8 adc2_ready = 0;
void DMA2_Stream2_IRQHandler(void) 
{ 
  if (DMA_GetITStatus(DMA2_Stream2, DMA_IT_TCIF2)) 
  { 
    DMA_ClearITPendingBit(DMA2_Stream2, DMA_IT_TCIF2); 
    adc2_ready = 1;	
  } 
}

// ************************************************************
// ************************************************************

static void _GPIO_config(void)
{
  GPIO_InitTypeDef s;
  
  RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE);
  RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC, ENABLE);
	
  s.GPIO_Speed  = GPIO_Speed_50MHz;
  s.GPIO_Mode   = GPIO_Mode_AIN;
	s.GPIO_PuPd   = GPIO_PuPd_NOPULL;
  
  s.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1;
  GPIO_Init(GPIOB, &s);	
  
  s.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1 | GPIO_Pin_2 | GPIO_Pin_3 | GPIO_Pin_4 | GPIO_Pin_5;
  GPIO_Init(GPIOC, &s);	
}

void ANALOG_INPUT_Init(void)
{ 
  adc2_ready = 0;

  ANALOG_INPUT_USER_Init();  

	_GPIO_config();	

  // ***

  RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA2, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC1 | RCC_APB2Periph_ADC2 | RCC_APB2Periph_ADC3, ENABLE);

  // ***

  NVIC_InitTypeDef s;   
  s.NVIC_IRQChannel = DMA2_Stream2_IRQn;
  s.NVIC_IRQChannelPreemptionPriority = 3; s.NVIC_IRQChannelSubPriority = 0;
  s.NVIC_IRQChannelCmd = ENABLE;
  NVIC_Init(&s);

  // ***

  DMA_Cmd(DMA2_Stream0, DISABLE);
	ADC_Cmd(ADC1, DISABLE);
  ADC_Cmd(ADC2, DISABLE);
  ADC_Cmd(ADC3, DISABLE);
	
  _DMA_config(); 
  _ADC_config();
		
  ADC_SoftwareStartConv(ADC1);  
  ADC_SoftwareStartConv(ADC2);  
  ADC_SoftwareStartConv(ADC3);  
}

void ANALOG_INPUT_Task1ms(void)
{  
  ANALOG_INPUT_USER_Task1ms();
  
  #if 1
  // mi serve valutarlo a intervalli regolari altrimenti il filtro non ha senso
  if (adc2_ready)
  {
    adc2_ready = 0;
    ANALOG_INPUT_USER_Process__MOTs((u16*)&_ADC2_Converted_Values[0], _ADC2_BUFFER_SIZE);
    ADC_SoftwareStartConv(ADC2); // restart conv 
  }  
  #endif
}

void ANALOG_INPUT_TaskMain(void)
{
  ANALOG_INPUT_USER_TaskMain();

  if (ADC_GetFlagStatus(ADC1, ADC_FLAG_EOC) != RESET)
  {
    _ADC1_Converted_Values[0] = ADC_GetConversionValue(ADC1);
    ADC_SoftwareStartConv(ADC1);

    ANALOG_INPUT_USER_Process__H_FB((u16 *)&_ADC1_Converted_Values[0]);
  }

  if (ADC_GetFlagStatus(ADC3, ADC_FLAG_EOC) != RESET)
  {
    _ADC3_Converted_Values[0] = ADC_GetConversionValue(ADC3);
    ADC_SoftwareStartConv(ADC3);

    ANALOG_INPUT_USER_Process__MUX((u16 *)&_ADC3_Converted_Values[0]);
  }



  /*
  if (DMA_GetFlagStatus(DMA2_Stream0, DMA_FLAG_TCIF0) == SET) // end of conv
	{
    ANALOG_INPUT_USER_Process__MOTs((u16*)&_Converted_Values[0]);
    
    // restart conv
    DMA_ClearFlag(DMA2_Stream0, DMA_FLAG_TCIF0);
    ADC_SoftwareStartConv(ADC3);  
  }
  */
}
