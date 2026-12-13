#include "motors_types.h"
#include "motors_private.h"

void MOTORS__BTN7970_SINGLE(P_Motor m, const P_MotorConfig p/*, P_LocalParams local_params*/)
{
  if (m->Enable == OFF) // OFF (low side mosfets on)
  {
    *(p->in1) = 0;
    *(p->in2) = 0;
  }
  else
  {
    // qui dipende da quale mezzo ponte e' montato
    // uno dei 2 modi (REV/FWD) non funziona 
    
    if (m->Duty == 0) // STOP (low side mosfets on)
    {
      *(p->in1) = 0;
      *(p->in2) = 0;
    }
    else if (m->Duty < 0) // REV
    {
      *(p->in1) = -m->Duty;
      *(p->in2) = 0;
    }
    else // FWD
    {      
      *(p->in1) = 0;
      *(p->in2) = +m->Duty;
    }
  }
}
