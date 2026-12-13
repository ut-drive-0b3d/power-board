#include "laser.h"
#include "laser_if.h"

void LASER_Power(t_ENABLE en)
{
  if (en == OFF)
  {
    _LASER_POWER_OFF();
    SYSTEM_DATA.LaserStatus.PowerSupplyEnabled = 0;
  }
  else
  {
    _LASER_POWER_ON();
    SYSTEM_DATA.LaserStatus.PowerSupplyEnabled = 1;
  }
}

u8 LASER_Is_ProtectedAreaDetected(void)
{
  return _LASER_IS_PROT_AREA();
}

u8 LASER_Is_WarningAreaDetected(void)
{
  return _LASER_IS_WARN_AREA();
}

void LASER_Init(void)
{
  LASER_Power(OFF);
  HW.DIG_OUT.CART_CONFIRM = 0;
}

void LASER_Task1ms(void)
{
  SYSTEM_DATA.LaserStatus.ProtectedAreaDetected = LASER_Is_ProtectedAreaDetected();
  SYSTEM_DATA.LaserStatus.WarningAreaDetected = LASER_Is_WarningAreaDetected();
  SYSTEM_DATA.LaserStatus._free1 = 0;

  // Mantiene basso B2. La richiesta del campo piccolo non e' usata.
  HW.DIG_OUT.CART_CONFIRM = 0;
}
