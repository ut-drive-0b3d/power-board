#include "pid_regulators.h"

static u8 _search_i(s16 var, s16 *vector, u8 len)
{
  u8 i;
  for (i = 0; i < len; i++)
    if (var < vector[i])
      return i;
  return len; // maggiore dell'ultimo elemento in lista
}

static s32 _interp(s32 x, s32 x0, s32 x1, s32 y0, s32 y1)
{
  s32 y;
  s32 dx = x1 - x0;
  if (dx == 0) return y1;
  y = y1 - y0;
  y *= (x - x0);
  y /= dx;
  y += y0; // = (x - x0) * (y1 - y0) / (x1 - x0) + y0    
  return y;
}

static s16 _get_k_X100(s16 error, s16 speed, t_BP *bp, u8 *m)
{
  s16 X_FACTOR = 4;
  s16 k;
  u8 pos_x = _search_i(error, bp->Error, BP_ERROR_SIZE);
  u8 pos_y = _search_i(speed, bp->Speed, BP_SPEED_SIZE);

  if (pos_x == 0)
  {
    if (pos_y == 0)
    {
      k = (s16)m[0]; // primo elemento della prima riga
      k *= X_FACTOR;
    }
    else if (pos_y == BP_SPEED_SIZE)
    {
      k = (s16)m[BP_ERROR_SIZE * (BP_SPEED_SIZE - 1)]; // primo elemento della ultima riga
      k *= X_FACTOR;
    }
    else
    {
      // sono in mezzo alla prima colonna
      s32 mid1 = (s16)m[BP_ERROR_SIZE * (pos_y - 1) + pos_x] * X_FACTOR;
      s32 mid2 = (s16)m[BP_ERROR_SIZE * (pos_y - 0) + pos_x] * X_FACTOR;
      s32 s1 = bp->Speed[pos_y - 1];
      s32 s2 = bp->Speed[pos_y - 0];
      s32 res = _interp(speed, s1, s2, mid1, mid2);
      k = (s16)res;
    }
  } 
  else if (pos_x == BP_ERROR_SIZE)
  {
    if (pos_y == 0)
    {
      k = (s16)m[BP_ERROR_SIZE - 1]; // ultimo elemento della prima riga
      k *= X_FACTOR;
    }
    else if (pos_y == BP_SPEED_SIZE)
    {
      k = (s16)m[(BP_ERROR_SIZE * BP_SPEED_SIZE) - 1]; // ultimo elemento della ultima riga
      k *= X_FACTOR;
    }
    else
    {
      // sono in mezzo alla ultima colonna
      s32 mid1 = (s16)m[BP_ERROR_SIZE * (pos_y - 1) + pos_x - 1] * X_FACTOR;
      s32 mid2 = (s16)m[BP_ERROR_SIZE * (pos_y - 0) + pos_x - 1] * X_FACTOR;
      s32 s1 = bp->Speed[pos_y - 1];
      s32 s2 = bp->Speed[pos_y - 0];
      s32 res = _interp(speed, s1, s2, mid1, mid2);
      k = (s16)res;
    }
  }
  else
  {
    if (pos_y == 0)
    {
      // sono in mezzo alla prima riga
      s32 mid1 = (s16)m[BP_ERROR_SIZE * (pos_y - 0) + pos_x - 1] * X_FACTOR;
      s32 mid2 = (s16)m[BP_ERROR_SIZE * (pos_y - 0) + pos_x - 0] * X_FACTOR;
      s32 e1 = bp->Error[pos_x - 1];
      s32 e2 = bp->Error[pos_x - 0];
      s32 res = _interp(error, e1, e2, mid1, mid2);
      k = (s16)res;
    }
    else if (pos_y == BP_SPEED_SIZE)
    {
      // sono in mezzo alla ultima riga
      s32 mid1 = (s16)m[BP_ERROR_SIZE * (pos_y - 1) + pos_x - 1] * X_FACTOR;
      s32 mid2 = (s16)m[BP_ERROR_SIZE * (pos_y - 1) + pos_x - 0] * X_FACTOR;
      s32 e1 = bp->Error[pos_x - 1];
      s32 e2 = bp->Error[pos_x - 0];
      s32 res = _interp(error, e1, e2, mid1, mid2);
      k = (s16)res;
    }
    else
    {        
      // sono in mezzo alla mappa
      s32 r1v1 = (s16)m[BP_ERROR_SIZE * (pos_y - 1) + pos_x - 1] * X_FACTOR;
      s32 r1v2 = (s16)m[BP_ERROR_SIZE * (pos_y - 1) + pos_x - 0] * X_FACTOR;
      s32 r2v1 = (s16)m[BP_ERROR_SIZE * (pos_y - 0) + pos_x - 1] * X_FACTOR;
      s32 r2v2 = (s16)m[BP_ERROR_SIZE * (pos_y - 0) + pos_x - 0] * X_FACTOR;
      s32 e1 = bp->Error[pos_x - 1];
      s32 e2 = bp->Error[pos_x - 0];
      s32 mid1 = _interp(error, e1, e2, r1v1, r1v2);
      s32 mid2 = _interp(error, e1, e2, r2v1, r2v2);
      s32 s1 = bp->Speed[pos_y - 1];
      s32 s2 = bp->Speed[pos_y - 0];
      s32 res = _interp(speed, s1, s2, mid1, mid2);
      k = (s16)res;
    }
  }
  return k;
}

void PID_Regulator(t_PidVars *v, t_PidParams *p)
{
    s32 out;
    s32 i_min = (s32)p->IntegralSumTempLimits.Min * 1000;
    s32 i_max = (s32)p->IntegralSumTempLimits.Max * 1000;

    // ***

    v->Kp_X100 = _get_k_X100(v->error, v->speed, &p->BP, p->M_KpFactor);
    v->Ki_X100 = _get_k_X100(v->error, v->speed, &p->BP, p->M_KiFactor);
    
    // ***

    v->CurrentKp = (s32)(p->Kp.Gain * v->Kp_X100) / 100;
    v->CurrentKi = (s32)(p->Ki.Gain * v->Ki_X100) / 100;

    // ***
    
    v->proportional_term = v->CurrentKp * v->error;
    
    v->integral_sum_temp_X1000 += (s32)v->error * (S32)v->dt_ms; // andrebbe diviso per 1000, visto che e' in ms
    
    if (v->integral_sum_temp_X1000 > i_max)
    {
      v->integral_sum_temp_X1000 = i_max;
    } 
    else if (v->integral_sum_temp_X1000 < i_min)
    { 
      v->integral_sum_temp_X1000 = i_min;
    }

    v->integral_term = v->CurrentKi * v->integral_sum_temp_X1000;
        
    // ***
        
    out = v->proportional_term / p->Kp.Divisor + v->integral_term / p->Ki.Divisor;
    
    if (out > p->OutputLimits.Max)
    {
      out = p->OutputLimits.Max;
    }
    else if (out < p->OutputLimits.Min)
    {
      out = p->OutputLimits.Min;
    }
    
    v->out = (s16)out;    
}
