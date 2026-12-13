#include "motors_types.h"
#include "motors_private.h"

void MOTORS__MC33931(P_Motor m, const P_MotorConfig p/*, P_LocalParams local_params*/)
{
  if (m->Enable == OFF)
  {
    *(p->in1) = 0;
    *(p->in2) = 0;
  }
  else
  {
    if (m->Duty == 0) // STOP
    {      
      *(p->in1) = 0;
      *(p->in2) = 0;
    }
    else if (m->Duty < 0) // REV (ATTUATORE UP)
    {      
      *(p->in1) = 0;
      *(p->in2) = -m->Duty;
    }
    else // FWD (ATTUATORE DOWN)
    {
      *(p->in1) = +m->Duty;
      *(p->in2) = 0;
    }
  }
  
}
