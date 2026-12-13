#ifndef __MAIN_COMM_STATUS_TYPES_H
#define __MAIN_COMM_STATUS_TYPES_H

#include "basetypes.h"

// *****************************************************************************

typedef struct {
  u16 vdda;			  // valore calcolato della tensione di alimentazione del micro
  s16 cpu_temp;	  // temperatura della cpu in degC x 10
  u16 conv_time;  // tempo di conversione di tutti i sensori
} t_MAIN_COMM_Status_System;	

typedef struct {
  u8 posx_outrange:1;
  u8 posx_updated:1;
  u8 tag_valid:1;
  u8 tag_in_range:1;
  u8 calib_running:1;
  u8 _pad0:3;
} t_MAIN_COMM_Status_Flags;

typedef struct {
  u8 code[/*RFID_READER_TAG_SIZE*/ 5];
} t_MAIN_COMM_Status_Tag;

typedef struct {
  s16 value;
  s16 center;
} t_MAIN_COMM_Status_PosxArea;

typedef struct {
  s8 s1;
  s8 s2;
  s8 s3;
  s8 s4;  
} t_MAIN_COMM_Status_ZerosExt;

typedef struct {                          // ** offset
  t_MAIN_COMM_Status_System    sys;       //  0
  t_MAIN_COMM_Status_Flags     flags;     //  6
  t_MAIN_COMM_Status_Tag       tag;       //  7 - codice dell'ultimo tag trovato
  t_MAIN_COMM_Status_PosxArea  aree[2];   // 12
  t_MAIN_COMM_Status_ZerosExt  zext;		  // 20 - sono i 4 zero dei sensori esterni
} t_MAIN_COMM_Status;   									// totale: 24 byte

#endif
