#include "MAIN_COMM.h"
#include "utils_usart.h"
#include "Checksum32.h"
#include "MAIN_COMM_UART_Setup.h"
#include "MAIN_COMM_Config.h"

// *****************************************************************************
// *****************************************************************************
// *****************************************************************************

extern void MAIN_COMM_User_Init(void);
extern void MAIN_COMM_User_Task1ms(void);
extern u16  MAIN_COMM_User_Timeout(u8 *b);
extern u16  MAIN_COMM_User_ReadyToSend(u8 *b);
extern u8   MAIN_COMM_User_MessageReceived(u8 *b);

extern void MAIN_COMM_Config_DE_GpioInit(void);
extern void MAIN_COMM_Config_TxMode(void);
extern void MAIN_COMM_Config_RxMode(void);

// *****************************************************************************
// *****************************************************************************
// *****************************************************************************

#define BUFFER_SIZE                     1024+8 /* dimensione complessiva del buffer */ + 16 /* margine di safety ... */
#define BUFFER_LEN_HEADER               4
#define BUFFER_LEN_CRC                  4
#define BUFFER_OVERHEAD                 BUFFER_LEN_HEADER + BUFFER_LEN_CRC
#define BUFFER_MAX_PAYLOAD              BUFFER_SIZE - BUFFER_OVERHEAD

#define B0_DATALEN1                     b[0] // nei primi 2 byte abbiamo la lunghezza dei dati
#define B1_DATALEN2                     b[1] 
#define B2_ADDR                         b[2] // qui abbiamo l'address
#define B3_CMD                          b[3] // qui abbiamo il comando

#define RX_BYTE_TIMEOUT                 100 // reload del timeout, impostare a 100ms

// *****************************************************************************
#define UART_ERRORS_MAX 5

typedef struct {
  u8  b[BUFFER_SIZE];
  u8  tx_mode;
  u8  uart_errors;
  u8  receiver_status;
  u8  start_tx;
  u8  rx_status;
  u8  _pad0;
  u16 rx_byte_timeout;
  u16 tx_pos;
  u16 bytes_to_send;
  u16 timer_send;
  u16 _pad1;
} MComm_t;
__IO MComm_t MComm;

// *****************************************************************************

static void _init_driver(void)
{
  MAIN_COMM_Config_DE_GpioInit();
  MAIN_COMM_Config_TxMode();    
  MAIN_COMM_UART_Setup(MAIN_COMM_UART_BPS);
}
void MAIN_COMM_Init(void)
{ 
  _init_driver();  
  MComm.tx_mode = 1;
  MComm.uart_errors = 0;
  MComm.receiver_status = 0;
  MComm.start_tx = 0;
  MComm.rx_status = 0;
  MComm.rx_byte_timeout = 0;
  MComm.tx_pos = 0;   
  MComm.bytes_to_send = 0;
  MComm.timer_send = 0;  
	MAIN_COMM_User_Init();
}
void MAIN_COMM_TaskMain(void)
{
  u16 payload;
  if (MComm.start_tx) 
  {
    MComm.start_tx = 0;
    MComm.tx_mode = 1;
    MAIN_COMM_Config_TxMode();
    USART_ITConfig(MAIN_COMM_UART, USART_IT_TXE, ENABLE);
  }
  if (MComm.tx_mode)
  {    
    MComm.rx_status = 100;
  }
  switch (MComm.rx_status)
  {
    case 0:
      MAIN_COMM_UART_DMA_Start((u8*)&MComm.b[0], BUFFER_LEN_HEADER);
      MComm.rx_byte_timeout = 100;
      MComm.rx_status = 1;
      break;
    case 1:
      if (!MComm.rx_byte_timeout) 
      {
        MComm.rx_status = 100;
      }
      else if (MAIN_COMM_UART_DMA_IsRxComplete())
      {
        MAIN_COMM_UART_DMA_Stop();
        payload = *(u16*)(&MComm.b[0]);
        if (payload > BUFFER_MAX_PAYLOAD) 
        {
          MComm.rx_status = 100;
        }
        else
        {
          MAIN_COMM_UART_DMA_Start((u8*)&MComm.b[4], payload + BUFFER_LEN_CRC);
          MComm.rx_byte_timeout = MComm.timer_send; // in questa var c'e' il tempo che mi rimane per ricevere il resto
          MComm.rx_status = 2;
        }          
      }
      break;
    case 2:
      if (!MComm.rx_byte_timeout) MComm.rx_status = 100;
      else if (MAIN_COMM_UART_DMA_IsRxComplete())
      {
        MAIN_COMM_UART_DMA_Stop();
        if (Checksum32_VerifyBuffer((u8*)MComm.b, *(u16*)(&MComm.b[0]) + BUFFER_LEN_HEADER))
        {
          MComm.receiver_status = 1;
          MComm.uart_errors = 0;          
          MAIN_COMM_User_MessageReceived((u8*)MComm.b);          
          STATS_UpdateMessageRxCounter();
        }
        else
        {
          STATS_UpdateCrcErrorCounter();
        }
        MComm.rx_status = 100;
      }
      break;
    case 100:
      MAIN_COMM_UART_DMA_Stop();
      MComm.rx_status = 0; // se sono in _tx_mode mi viene rimesso a 100 !!
      break;
  }
}
void MAIN_COMM_Task1ms(void)
{  
  if (MComm.rx_byte_timeout) MComm.rx_byte_timeout--;
  if (MComm.timer_send)
  {
    MComm.timer_send--;
  }
  else if (!MComm.receiver_status)
  {
    MComm.receiver_status = 2;
    STATS_UpdateTimeoutCounter();    
    MComm.timer_send = MAIN_COMM_User_Timeout((u8*)MComm.b);    
  }
  else 
  {    
    u16 timeout_time = MAIN_COMM_User_ReadyToSend((u8*)MComm.b);
    if (timeout_time == 0)
    {
      // niente da fare, aspetto un po' prima di riprovare a inviare qualcosa
      MComm.timer_send = 500;
    }
    else
    {
      // il messaggio e' pronto, lo invio
      MComm.timer_send = timeout_time;

      u16 len = *(u16*)(&MComm.b[0]);  
      Checksum32_Append((u8*)MComm.b, len + BUFFER_LEN_HEADER);
      MComm.bytes_to_send = len + BUFFER_OVERHEAD;
      MComm.tx_pos = 0;   
      MComm.start_tx = 1;
      MComm.receiver_status = 0;
    }
  }  
  MAIN_COMM_User_Task1ms();
}

// *****************************************************************************

#ifndef MAIN_COMM_UART_IRQ_HANDLER
	#error "uart irq not def"
#endif
void MAIN_COMM_UART_IRQ_HANDLER(void)
{
  // *** RXNE ***
  // ricezione fatta con il DMA
  
  // *** TXE ***
  if (USART_GetITStatus(MAIN_COMM_UART, USART_IT_TXE) != RESET)
  {
    if (MComm.tx_pos < MComm.bytes_to_send)
    {
      u8 b = MComm.b[MComm.tx_pos++];
      USART_SendData(MAIN_COMM_UART, b);
    }
    else
    {
      USART_ITConfig(MAIN_COMM_UART, USART_IT_TC, ENABLE);
      USART_ITConfig(MAIN_COMM_UART, USART_IT_TXE, DISABLE);
      MComm.bytes_to_send = 0;
      MComm.tx_pos = 0;   
      MComm.start_tx = 0;
    }
  }

  // *** TC ***
  if (USART_GetITStatus(MAIN_COMM_UART, USART_IT_TC) != RESET)
  {
    USART_ITConfig(MAIN_COMM_UART, USART_IT_TC, DISABLE);
    MAIN_COMM_Config_RxMode();
    MComm.tx_mode = 0;
    STATS_UpdateMessageTxCounter();
  }
  
  // *** ERRORS ***
  if (UTILS_USART_GetErrors(MAIN_COMM_UART))
  {
    USART_ReceiveData(MAIN_COMM_UART); // questo resetta anche il flag degli errori    
    STATS_UpdateUartErrorCounter();
        
    MComm.bytes_to_send = 0;
    MComm.tx_pos = 0;   
    MComm.start_tx = 0;
    
    if (++MComm.uart_errors > UART_ERRORS_MAX)
    {
      MComm.uart_errors = 0;
      _init_driver();
    }
  }
}
