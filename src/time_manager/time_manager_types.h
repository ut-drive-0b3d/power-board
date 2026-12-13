#ifndef __TIME_MANAGER_TYPES_H
#define __TIME_MANAGER_TYPES_H	

#include "basetypes.h"

// ************************************************************

typedef struct 
{
  u8  h;  						// hours since midnight - [0,23]
  u8  m;   						// minutes after the hour - [0,59]
  u8  s;   						// seconds after the minute - [0,59]
  u8  D;  						// day of the month - [1,31]
  u8  M;   						// months [1,12]
  u8  Y; 							// years dal 2000
  u16 DaysSince1Jan; 	// days since January 1 - [0,365]
	u32 SecondsSince70;	// numero di secondi dal 1970
  u8  WorkTime;
  u8  PauseTime;
  u16 dummy;
} t_LocalTime; // 16 byte

// ************************************************************

typedef struct {
  u8 hStart;
  u8 mStart;
  u8 hStop;
  u8 mStop;
} t_EE_TimeRange;

#define TIME_MANAGER_BREAKS_NUM   8
typedef struct {
  t_EE_TimeRange Day;                               // quando comincia e quando finisce la giornata
  t_EE_TimeRange Breaks[TIME_MANAGER_BREAKS_NUM];   // descrizione pause
} t_EE_WorkDay;
// TOTALE: 36byte

#endif
