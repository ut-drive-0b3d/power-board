
// *****************************************************************************
// *****************************************************************************
// *****************************************************************************

#include "HW.h"
#include "MAIN_COMM_Mag.h"

// ****************************************************************************

#define DEFAULT_TIMER_SEND_RELOAD_VALUE   5
static u8 _power_off = 1;

void MAIN_COMM_User_Init(void)
{
  _power_off = 1;
  MAIN_COMM_MAG_Init();    
}

void MAIN_COMM_User_Task1ms(void)
{  
  MAIN_COMM_MAG_Task1ms();  
}

u16 MAIN_COMM_User_ReadyToSend(u8 *b)
{
  if (!HW_SensorsBar_IsON())
  { 
    _power_off = 1;
    MAIN_COMM_MAG_TaskPowerOff();  
    return 0; // nessun msg da inviare
  }  
  if (_power_off)
  {
    _power_off = 0;
    MAIN_COMM_MAG_Restart_cb();  
    return 0; // nessun msg da inviare
  }
  if (MAIN_COMM_MAG_TxReady()) return MAIN_COMM_MAG_TransmitMessage(b);
  return 0; // sarei dovuto uscire prima, msg non pronto
}

// questa viene chiamata tutte le volte che dopo l'invio non ricevo risposta entro un certo tempo
// ritorna dopo quanto tempo fare il successivo invio
u16 MAIN_COMM_User_Timeout(u8 *b)
{
  // b[0], b[1] : len
  // b[2] : dest
  // b[3] : cmd  
  switch (b[2])
  {  
    case 1: // MAG BOARD
      MAIN_COMM_MAG_Timeout(b[3] /*cmd*/);
      return 100; // aspetto un po' prima di fare un'altra richiesta    
  }
  // tempo molto breve perche' cosi' passo subito a leggere i mag
  return DEFAULT_TIMER_SEND_RELOAD_VALUE;
}

// questa viene chiamata quando ho ricevuto un messaggio
// il master ritorna sempre con 0
// (lo slave ritorna 1 se ha capito il messaggio e ha una risposta da mandare indietro)
u8 MAIN_COMM_User_MessageReceived(u8 *b)
{
  // b[0], b[1] : len
  // b[2] : dest
  // b[3] : cmd  
  switch (b[2])
  {  
    case 1: // MAG BOARD
      MAIN_COMM_MAG_MessageReceived(b[3], &b[4], *(u16*)(&b[0]));
      break;
  }
  return 0;
}
