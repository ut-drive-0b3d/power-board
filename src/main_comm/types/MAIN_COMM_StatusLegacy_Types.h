#ifndef __MAIN_COMM_STATUSLEGACY_TYPES_H
#define __MAIN_COMM_STATUSLEGACY_TYPES_H

#include "basetypes.h"
//#include "rfid_reader.h"

// *****************************************************************************

#define MAG_AREE_NUM_LEGACY 2
	
typedef struct {
  s32 area;   // peso di questa zona, se 0 allora NON DEFINITA
  s16 center; // centro pesato in maniera opportuna
  s8  i0;     // indice inizio
  s8  i1;     // indice fine  
} t_MAIN_COMM_StatusLegacy_MagArea;

typedef struct {
  t_MAIN_COMM_StatusLegacy_MagArea MagAree[MAG_AREE_NUM_LEGACY]; // 2 elementi perche' mi interessano solo le 2 aree piu' grandi 
  u16 Ultra1; 
  u16 Ultra2; 
  u16 IR1; 
  u16 IR2; 
  u16 Flags;
  u8  Errors;
  u8  TagCode[5];
} t_MAIN_COMM_StatusLegacy;

#endif
