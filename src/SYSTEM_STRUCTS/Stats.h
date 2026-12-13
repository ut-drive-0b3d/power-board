#ifndef __STATS_H
#define __STATS_H

#include "system.h"

typedef struct {
  union {
    struct {
      /*  0 */ u32 AnalogConversion; 
      /*  4 */ u32 TaskFastCounter;
      /*  8 */ u32 TaskMainCounter;
      /* 12 */ u32 TaskMainExecEvery1ms;
      /* 16 */ u32 SysTickReentering;
      /* 20 */ u32 MAIN_COMM_TxCounter;
      /* 24 */ u32 MAIN_COMM_RxCounter;
      /* 28 */ u16 MAIN_COMM_CrcErrors;
      /* 30 */ u16 MAIN_COMM_RxTimeout;  
      /* 32 */ u32 AUX_COMM_TxCounter;
      /* 36 */ u32 AUX_COMM_RxCounter;
      /* 40 */ u16 AUX_COMM_CrcErrors;
      /* 42 */ u16 AUX_COMM_RxTimeout;
      /* 44 */ u32 UpTime;										// da quanto tempo e' accesa la board, in secondi	 	
      /* 48 */ u16 StationZero_Counter;       // questo conta quante volte sono passato dalla stazione 0
      /* 50 */ u16 StationZero_LapTime;       // questo sono i secondi impiegati per completare l'ultimo giro	
      /* 52 */ u16 StationZero_Timer;
      /* 54 */ u8  EEvar_SaveCounter;
      /* 55 */ u8  __dummy0;
      /* 56 */ u32 SysTime; // da quanto tempo e' accesa la board, in centesimi di secondo --> 0xffffffff = 42949672 secondi = 11930 ora = 497 giorni
    };
    u8 byte_array[96];
  };
} t_Stats;

extern t_Stats Stats;

void Stats_Init(void);

#endif
