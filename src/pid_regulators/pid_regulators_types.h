#ifndef __PID_REGULATORS_TYPES_H
#define __PID_REGULATORS_TYPES_H

#include "basetypes.h"

// *****************************************************************************

typedef struct {
/*  0 */ s16 error;
/*  2 */ s16 speed;
/*  4 */ s16 dt_ms;
/*  6 */ s16 out;
/*  8 */ s16 CurrentKp;
/* 10 */ s16 CurrentKi;
/* 12 */ s16 Kp_X100;
/* 14 */ s16 Ki_X100;
/* 16 */ s32 integral_sum_temp_X1000;
/* 20 */ s32 proportional_term;
/* 24 */ s32 integral_term;
/* 28 */ u8  test_pid:1;
/*    */ u8  trigger_restore_defaults:1;
/*    */ u8  __free0:6;
/* 29 */ u8  __free1[3];
/* 32 = size */
} t_PidVars; 

// *****************************************************************************

typedef struct 
{
  s16 Gain;
  s16 Divisor;
} t_PidK;

typedef struct 
{
  s16 Min;
  s16 Max;
} t_PidLimits;

#define BP_ERROR_SIZE   9
#define BP_SPEED_SIZE   8

typedef struct 
{
  s16 Error[BP_ERROR_SIZE]; // x
  s16 Speed[BP_SPEED_SIZE]; // y
  s16 __pad;
} t_BP; // 36 byte

typedef struct 
{
  /*   0 */ t_PidK Kp; 
  /*   4 */ t_PidK Ki;
  /*   8 */ t_PidLimits OutputLimits;
  /*  12 */ t_PidLimits IntegralSumTempLimits;
  /*  16 */ t_BP BP;
  /*  52 */ u8 M_KpFactor[BP_ERROR_SIZE * BP_SPEED_SIZE]; // [res: 4, tot size: 72 byte]
  /* 124 */ u8 M_KiFactor[BP_ERROR_SIZE * BP_SPEED_SIZE];  
} t_PidParams; // 196 byte

#endif 
