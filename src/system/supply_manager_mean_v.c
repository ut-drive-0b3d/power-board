#include "supply_manager.h"
#include "SYSTEM_DATA.h"

// ************************************************************************************************

static u16 _timer = 0;
static u16 _index = 0;

#define V_SIZE 8
static u16 _v[V_SIZE];
static u16 _mean_v = 0;


#define MAX_DELTA_V 500   // mV
u8 SUPPLY_MANAGER_mean_v_IsStable(void)
{
  u8 i;
  for (i = 0; i < V_SIZE; i++)
  {
    if (_v[i] == 0) return 0;
    if (_v[i] < _mean_v - MAX_DELTA_V) return 0;
    if (_v[i] > _mean_v + MAX_DELTA_V) return 0;
  }
  return 1;
}

u16 SUPPLY_MANAGER_mean_v_GetValue(void)
{
  return _mean_v;
}

void SUPPLY_MANAGER_mean_v_Init(void)
{
  u8 i;
  for (i = 0; i < V_SIZE; i++) _v[i] = 0;
  _index = 0;
  _mean_v = 0;
  _timer = 0;
}

static u16 _calc(void)
{
  u8 i;
  u32 tot = 0;
  for (i = 0; i < V_SIZE; i++) 
    tot += (u32)_v[i];
  tot /= V_SIZE;
  return (u16)tot;
}

#define TIMER_RELOAD 500
void SUPPLY_MANAGER_mean_v_Task1ms(void)
{
  if (_timer) _timer--;
  else
  {
    _timer = TIMER_RELOAD;

    if (_index >= V_SIZE) 
    {
      _index = 0;
      _mean_v = _calc();
    }
    _v[_index++] = SYSTEM_DATA.PowerSupplies.Main;
  }
}
