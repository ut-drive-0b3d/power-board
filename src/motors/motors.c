#include "motors.h"
#include "motors_private.h"
#include "motors_conf.h"
#include "basetypes.h"

// ************************************************************

extern P_Motor _MOTORS_GetMotor(u16 index);

extern const t_MotorConfig motor_configs[];
extern const u16 _MOTORS_COUNT_;

// ************************************************************

extern void _MOTORS_CONF_Init(void);

// ************************************************************

void MOTORS_Init(void) 
{
  _MOTORS_CONF_Init();
}

extern void MOTORS__MC33931				(P_Motor m, const P_MotorConfig p);
extern void MOTORS__BTN7970_SINGLE(P_Motor m, const P_MotorConfig p);

#define DUTY_MAX   1000

void MOTORS_Task1ms(void)
{
  u16 i;
  
  for (i = 0; i < _MOTORS_COUNT_; i++)
  {
    P_Motor m = _MOTORS_GetMotor(i);
    
    if (m->_handled)
    {
      P_MotorConfig p = (P_MotorConfig)&motor_configs[i];
    
      if (m->Duty >  DUTY_MAX) m->Duty =  DUTY_MAX;
      if (m->Duty < -DUTY_MAX) m->Duty = -DUTY_MAX;
    
      if (p->en != 0)
      {
        // nei moduli specifici questa var può essere modificata 
        // se è necessaria una gestione diversa
        *(p->en) = (m->Enable == OFF) ? 0 : 1;
      }
      
      switch (p->drv_type)
      {
        default:
        case DRIVER_TYPE__NONE:
          // non faccio niente
          break;
        
        case DRIVER_TYPE__MC33931:
          MOTORS__MC33931(m, p);
          break;
        
        case DRIVER_TYPE__BTN7970_SINGLE:
          MOTORS__BTN7970_SINGLE(m, p);  
          break;
      }
        
      // calcolo della corrente
      if (m->Enable == OFF)
      {
        m->Current = 0;
      }
      else if (m->Duty == 0) // STOP
      {
        m->Current = 0;
      }
      else if (m->Duty < 0) // REV
      {
        m->Current 	= (p->calc_current_rev 	!= _F_CALC_CURRENT_NULL) ? p->calc_current_rev() 	: 0;				
      }
      else // FWD
      {
        m->Current 	= (p->calc_current_fwd 	!= _F_CALC_CURRENT_NULL) ? p->calc_current_fwd() 	: 0;				
      }
    }
  }
}
