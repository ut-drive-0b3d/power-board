#include "HOST_COMM.h"
#include "system.h"
#include "HOST_COMM_Internal.h"
#include "HW.h"

static const u32 uart_baud_rate = 115200;
static const u16 rx_timeout_ms = 10;
static const u16 tx_start_delay_ms = 5;

static void _nvic_init(void)
{
  NVIC_InitTypeDef s;

  // enable the USART Interrupt
  s.NVIC_IRQChannel = USART3_IRQn;
  s.NVIC_IRQChannelPreemptionPriority = 1;
  s.NVIC_IRQChannelSubPriority = 0;
  s.NVIC_IRQChannelCmd = ENABLE;
  NVIC_Init(&s);
}

static void _gpio_init(void)
{
  GPIO_InitTypeDef s;

  // USART3 uses PC10 for TX and PC11 for RX.
  GPIO_PinAFConfig(GPIOC, GPIO_PinSource10, GPIO_AF_USART3);
  GPIO_PinAFConfig(GPIOC, GPIO_PinSource11, GPIO_AF_USART3);

  s.GPIO_Pin = GPIO_Pin_10 | GPIO_Pin_11;
  s.GPIO_Mode = GPIO_Mode_AF;
  s.GPIO_Speed = GPIO_Speed_50MHz;
  s.GPIO_OType = GPIO_OType_PP;
  s.GPIO_PuPd = GPIO_PuPd_UP;
  GPIO_Init(GPIOC, &s);
}

static void _usart_init(void)
{
  USART_InitTypeDef s;

  // init USART
  s.USART_BaudRate = uart_baud_rate;
  s.USART_WordLength = USART_WordLength_8b;
  s.USART_StopBits = USART_StopBits_1;
  s.USART_Parity = USART_Parity_No;
  s.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
  s.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
  USART_Init(USART3, &s);

  // config IT
  USART_ITConfig(USART3, USART_IT_RXNE, ENABLE);
  USART_ITConfig(USART3, USART_IT_PE,   ENABLE);
  USART_ITConfig(USART3, USART_IT_ERR,  ENABLE);

  // enable USART
  USART_Cmd(USART3, ENABLE);
}

typedef struct {
  volatile u16 start_tx_delay;
  volatile u16 rx_timeout;
  u8  b[HOST_COMM_BUFFER_SIZE];
  u8  start_tx;
  volatile u8 bytes_to_read;
  volatile u8 rx_pos;
  volatile u8 bytes_to_send;
  volatile u8 tx_pos;
  volatile u8 message_received;
} HOST_COMM_UART_t;
static HOST_COMM_UART_t comm;

// *****************************************************************************

static void _rx_byte(u8 b)
{
  if (comm.message_received) return; // ho ricevuto un messaggio, fino a che non l'ho elaborato non faccio altro
  if (comm.bytes_to_send) return; // se devo trasmettere dei bytes -> RETURN (per non aggiungere nulla al buffer condiviso)
  if (!comm.rx_timeout)
  {
    comm.bytes_to_read = 0;
    comm.rx_pos = 0;
  }
  comm.rx_timeout = rx_timeout_ms;

  if (comm.rx_pos < HOST_COMM_BUFFER_SIZE)
    comm.b[comm.rx_pos++] = b;

  if (comm.rx_pos == 1)
  {
    if (comm.b[0] > HOST_COMM_BUFFER_MAX_DATALEN)
    {
      comm.bytes_to_read = 0;
      comm.rx_pos = 0;
    }
    else
    {
      comm.bytes_to_read = (u8)(comm.b[0] + HOST_COMM_BUFFER_OVERHEAD);
    }
  }
  else if (comm.rx_pos >= comm.bytes_to_read)
  {
    comm.message_received = 1;
  }
}

void HOST_COMM_UART_Init(void)
{
  comm.rx_timeout = 0;
  comm.start_tx_delay = 0;
  comm.start_tx = 0;
  comm.bytes_to_read = 0;
  comm.rx_pos = 0;
  comm.bytes_to_send = 0;
  comm.tx_pos = 0;
  comm.message_received = 0;
  HW.DIG_OUT.BT_RESET = 0; // Keep the BT module in reset while USART3 is used.

  _nvic_init();
  RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC, ENABLE);
  RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART3, ENABLE);
  _gpio_init();
  _usart_init();
}

void HOST_COMM_UART_DeInit(void)
{
  NVIC_DisableIRQ(USART3_IRQn);
  USART_DeInit(USART3);
  NVIC_ClearPendingIRQ(USART3_IRQn);
}

void HOST_COMM_UART_Task1ms(void)
{
  if (comm.rx_timeout) comm.rx_timeout--;
  if (comm.start_tx_delay) comm.start_tx_delay--;
}

void HOST_COMM_UART_TaskMain(void)
{
  if (comm.message_received)
  {
    switch (HOST_COMM_ProcessCommand(comm.b, comm.bytes_to_read, comm.b))
    {
      case HOST_COMM_PROC_CMD_RES__NO_ANSWER:
        break;
      case HOST_COMM_PROC_CMD_RES__SEND_MSG:
        comm.bytes_to_send = (u8)(comm.b[0] + HOST_COMM_BUFFER_OVERHEAD);
        comm.tx_pos = 0;
        comm.start_tx = 1; // faccio partire la trasmissione
        comm.start_tx_delay = tx_start_delay_ms;
        break;
      case HOST_COMM_PROC_CMD_RES__CRC_ERR:
        // esco, ho un problema con il crc, dati non validi
        break;
      case HOST_COMM_PROC_CMD_RES__NOT_FOUND:
        break;
    }

    comm.bytes_to_read = 0;
    comm.rx_pos = 0;

    comm.message_received = 0;
  }
  if (comm.start_tx && !comm.start_tx_delay)
  {
    USART_ITConfig(USART3, USART_IT_TXE, ENABLE);
    comm.start_tx = 0;
  }
}

// *****************************************************************************

__IO u32 irq_counter = 0;
__IO u32 irq_err_counter = 0;

void USART3_IRQHandler(void)
{
  irq_counter++;

  // Reading SR followed by DR clears receive errors on the STM32F407.
  u32 status = USART3->SR;
  if (status & (USART_FLAG_PE | USART_FLAG_ORE | USART_FLAG_NE | USART_FLAG_FE))
  {
    (void)USART3->DR;
    irq_err_counter++;
    if (!comm.message_received)
      comm.rx_timeout = 0;
  }
  else if (status & USART_FLAG_RXNE)
  {
    u8 b = USART_ReceiveData(USART3);
    _rx_byte(b);
  }

  if (USART_GetITStatus(USART3, USART_IT_TXE) != RESET)
  {
    if (comm.tx_pos < comm.bytes_to_send)
    {
      u8 b = comm.b[comm.tx_pos++];
      USART_SendData(USART3, b);
    }
    else
    {
      USART_ITConfig(USART3, USART_IT_TXE, DISABLE);
      comm.bytes_to_send = 0;
      comm.tx_pos = 0;
    }
  }
}
