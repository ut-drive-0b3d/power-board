#ifndef __MOTORS_TYPES_H
#define __MOTORS_TYPES_H

#include "basetypes.h"

typedef struct {
  s16       Duty;        // in [-1000..+1000]
  t_ENABLE  Enable;      // in
  u8        _handled:1;  // in (se 0 allora non gestito dal modulo motors)
  u8        _free:7;
  s16       Current;     // out [in mA se possibile]
  u16       __not_used;  // ... prima c'era la bemf
} t_Motor, *P_Motor; // 8 byte

typedef struct {
/*  0 */ t_Motor ATTUATORE;
/*  8 */ t_Motor dummy_ATT;
/* 16 */ t_Motor MOT1;
/* 24 */ t_Motor MOT2;
/* 32 */ t_Motor __free__MOT1_FULL_H; // Riservato per mantenere il layout di SYSTEM_DATA
/* 40 */ t_Motor __free__MOT2_FULL_H; // Riservato per mantenere il layout di SYSTEM_DATA
/* 48 = size */
} t_Motors, *P_Motors;

#endif
