#ifndef __DIG_OUT_H
#define __DIG_OUT_H

#include "basetypes.h"
#include "dig_out_conf.h"

void DIG_OUT_Init(void);
void DIG_OUT_Task1ms(void);

// ****************************************************************************
// con le funzioni che seguono posso pilotare immediatamente il PIN
// senza attendere che il task venga chiamato
// [utile ad esempio nei moduli della RS485]

void DIG_OUT_On(t_DIG_OUT_Types i);
void DIG_OUT_Off(t_DIG_OUT_Types i);
void DIG_OUT_Toggle(t_DIG_OUT_Types i);

#endif
