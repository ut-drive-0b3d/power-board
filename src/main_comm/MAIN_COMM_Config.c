#include "MAIN_COMM_Config.h"
#include "dig_out.h"

// *****************************************************************************
// *****************************************************************************
// *****************************************************************************

void MAIN_COMM_Config_DE_GpioInit(void)
{  
}

void MAIN_COMM_Config_TxMode()
{ 
  DIG_OUT_On(DIG_OUT__MAIN_COMM_DE); // = 1 -> D enable (per trasmettere)
}

void MAIN_COMM_Config_RxMode()
{
  DIG_OUT_Off(DIG_OUT__MAIN_COMM_DE); // = 0 -> R enable (per ricevere)
}
