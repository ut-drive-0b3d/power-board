#include "MAIN_COMM_UART_Setup.h"
#include "MAIN_COMM_Config.h"

static void _nvic_init(void)
{
  NVIC_InitTypeDef s;

  // enable the USART Interrupt
  s.NVIC_IRQChannel = MAIN_COMM_UART_IRQ_CHANNEL;
  s.NVIC_IRQChannelPreemptionPriority = 0; s.NVIC_IRQChannelSubPriority = 1;
  s.NVIC_IRQChannelCmd = ENABLE;
  NVIC_Init(&s);
}

static void _clock_init(void)
{
  // clock GPIOx
  MAIN_COMM_GPIO_CLOCK_CMD(MAIN_COMM_GPIO_RCC, ENABLE);
  
  // clock USART
  MAIN_COMM_UART_CLOCK_CMD(MAIN_COMM_UART_RCC, ENABLE);

  /* Enable the DMA clock */
  RCC_AHB1PeriphClockCmd(MAIN_COMM_USART_DMAx_CLK, ENABLE);    
}

static void _gpio_init(void)
{
  GPIO_InitTypeDef s;
  
  // Connect PXx to USARTx_Tx
  GPIO_PinAFConfig(MAIN_COMM_GPIO_PORT, 
                   MAIN_COMM_GPIO_TX_PIN_SOURCE, 
                   MAIN_COMM_GPIO_AF);

  // Connect PXx to USARTx_Rx
  GPIO_PinAFConfig(MAIN_COMM_GPIO_PORT, 
                   MAIN_COMM_GPIO_RX_PIN_SOURCE, 
                   MAIN_COMM_GPIO_AF);
  
  // Configure USART Tx as alternate function push-pull
  s.GPIO_Pin = MAIN_COMM_GPIO_TX_PIN;
  s.GPIO_Mode = GPIO_Mode_AF;
  s.GPIO_Speed = GPIO_Speed_50MHz;
  s.GPIO_OType = GPIO_OType_PP;
  s.GPIO_PuPd = GPIO_PuPd_UP;
  GPIO_Init(MAIN_COMM_GPIO_PORT, &s);
    
  // Configure USART Rx as alternate function push-pull
  s.GPIO_Pin = MAIN_COMM_GPIO_RX_PIN;
  GPIO_Init(MAIN_COMM_GPIO_PORT, &s);
}

static void _usart_init(u32 bps)
{
  USART_InitTypeDef s;
    
  USART_OverSampling8Cmd(MAIN_COMM_UART, ENABLE);

  // init USART
  s.USART_BaudRate = bps;
  s.USART_WordLength = USART_WordLength_8b;
  s.USART_StopBits = USART_StopBits_1;
  s.USART_Parity = USART_Parity_No;
  s.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
  s.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
  USART_Init(MAIN_COMM_UART, &s);

  // config IT
  //USART_ITConfig(MAIN_COMM_UART, USART_IT_RXNE, ENABLE);
  
  // enable USART
  USART_Cmd(MAIN_COMM_UART, ENABLE);

  MAIN_COMM_UART_DMA_Init();
	//MAIN_COMM_UART_DMA_Start --> lo start viene poi dato da fuori !!! senza rifare l'init
}

// *****************************************************************************

DMA_InitTypeDef DMA_InitStructure;
//extern __IO u8 main_comm_dma_buffer[1024];

u8 MAIN_COMM_UART_DMA_IsRxComplete(void)
{
	if (DMA_GetFlagStatus(MAIN_COMM_USART_RX_DMA_STREAM, MAIN_COMM_USART_RX_DMA_FLAG_TCIF) != RESET)
		return 1;
	return 0;
}

void MAIN_COMM_UART_DMA_Start(u8 *b /* deve essere possibile fare il cast a u32* !!! */, u16 bytes_to_read)
{
  DMA_InitStructure.DMA_Memory0BaseAddr = (uint32_t)&b[0];              // !!!!!!!!
  DMA_InitStructure.DMA_BufferSize = (uint16_t)bytes_to_read;           // !!!!!!!!

  DMA_Init(MAIN_COMM_USART_RX_DMA_STREAM, &DMA_InitStructure);

	/* Enable the USART Rx DMA request */
  USART_DMACmd(MAIN_COMM_UART, USART_DMAReq_Rx, ENABLE);   

  /* Enable the DMA RX Stream */
  DMA_Cmd(MAIN_COMM_USART_RX_DMA_STREAM, ENABLE);
}

void MAIN_COMM_UART_DMA_Stop(void)
{
	/* Clear all DMA Streams flags */
	DMA_ClearFlag(MAIN_COMM_USART_RX_DMA_STREAM, MAIN_COMM_USART_RX_DMA_FLAG_HTIF | MAIN_COMM_USART_RX_DMA_FLAG_TCIF); 

	/* Disable the DMA Rx Stream */
	DMA_Cmd(MAIN_COMM_USART_RX_DMA_STREAM, DISABLE);
		
	/* Disable the USART Rx DMA requests */
	USART_DMACmd(MAIN_COMM_UART, USART_DMAReq_Rx, DISABLE);
}

void MAIN_COMM_UART_DMA_Init(void)
{
	DMA_DeInit(MAIN_COMM_USART_RX_DMA_STREAM);

  //DMA_InitStructure.DMA_Memory0BaseAddr = (uint32_t)&main_comm_dma_buffer[0];             // !!!!!!!!
  //DMA_InitStructure.DMA_BufferSize = (uint16_t)2;                                         // !!!!!!!!

  DMA_InitStructure.DMA_Channel = MAIN_COMM_USART_RX_DMA_CHANNEL;
  DMA_InitStructure.DMA_DIR = DMA_DIR_PeripheralToMemory; 
  DMA_InitStructure.DMA_PeripheralBaseAddr = MAIN_COMM_USART_DR_ADDRESS;
  DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;
  DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable;
  DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte;
  DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_Byte;
  DMA_InitStructure.DMA_Mode = DMA_Mode_Normal;
  DMA_InitStructure.DMA_Priority = DMA_Priority_VeryHigh;
  DMA_InitStructure.DMA_FIFOMode = DMA_FIFOMode_Disable; // DMA_FIFOMode_Enable;
  DMA_InitStructure.DMA_FIFOThreshold = DMA_FIFOThreshold_Full;
  DMA_InitStructure.DMA_MemoryBurst = DMA_MemoryBurst_Single;
  DMA_InitStructure.DMA_PeripheralBurst = DMA_PeripheralBurst_Single;  
}

void MAIN_COMM_UART_Setup(u32 bps)
{
  _nvic_init();
  _clock_init();
  _gpio_init();
  _usart_init(bps);
}
