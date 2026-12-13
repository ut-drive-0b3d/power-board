#ifndef __MAIN_COMM_VAR_H
#define __MAIN_COMM_VAR_H

#include "basetypes.h"
#include "MAIN_COMM_Info_Types.h"
#include "MAIN_COMM_Status_Types.h"

// ***

#define SYS_EE_REV   0x0100
typedef struct {
	u8  BUZZER_EN:1;          //  0
	u8  AI_FIXED_VDDA:1;			//    se 1 -> nel calcolo dei mV uso un valore fisso
	u8  _pad0:6;              //
	u8  _pad1[3];							//  1
  u8  AI_SAMPLE_TO_SKIP;    //  4
  u8  AI_SAMPLE_NUM;        //  5 
  u8  AI_SAMPLE_DELETE;     //  6 
  u8  _pad2;  							//  7
	u8  _pad3[4];							//  8
	u8  _pad4[4];							// 12
} t_MAIN_COMM_SYS_EE;       // *** size: 16 byte ***

// ***

typedef struct {
	u8 Skip1St; // numero di sensori da saltare all'inizio del vettore di zeri 
	u8 SkipEnd; // come sopra ma alla fine	
} t_MAIN_COMM_POSX_EE_Skip;

#define POSX_EE_REV   0x0100
typedef struct {
	t_MAIN_COMM_POSX_EE_Skip 	CalcMeanZeros;		//  0
	t_MAIN_COMM_POSX_EE_Skip 	CalcAreaZeros;		//  2
	s8  						          ZeroThOffset;			//  4
	u8  						          _pad0[3];					//  5
	s16 						          AreaValueTh;			//  8
	u16                       OutrangeTimeTh;		// 10
	u8  						          _pad1[4];					// 12
} t_MAIN_COMM_POSX_EE;			  			          // *** size: 16 byte ***

// ***

#define MAG_ZEROS_MUX_NUM   40
#define MAG_ZEROS_EXT_NUM   4

#define MAG_ZEROS_TOT       MAG_ZEROS_MUX_NUM + MAG_ZEROS_EXT_NUM /* = 44 */

typedef struct {
	u8 MuxCentral;	// valore del filtro per i sensori centrali
	u8 MuxOuter;		// valore del filtro per gli 8 sensori ai 2 estremi
	u8 Ext;					// valore del filtro per i 4 sensori "ext"
} t_MAG_EE_Filter;

typedef struct {
	s16               Offset[MAG_ZEROS_TOT];  //  0 valore settato dall'utente che viene aggiunto (+) allo zero calcolato
  t_MAG_EE_Filter 	kFilter;	              // 88
	u8                CalibTime;	            // 91 durata della calibrazione in decimi di secondo
} t_MAIN_COMM_MAG_EE_User;

// ***

typedef struct {
  t_MAIN_COMM_SYS_EE        sys;
  t_MAIN_COMM_POSX_EE       posx;
  t_MAIN_COMM_MAG_EE_User   mag_user;
} t_MAIN_COMM_EE;

typedef struct {
  t_MAIN_COMM_Info    info;
  t_MAIN_COMM_Status  status;
  t_MAIN_COMM_EE      ee;
} t_MAIN_COMM_Var;

// ***

extern __IO t_MAIN_COMM_Var MAIN_COMM_Var;

void MAIN_COMM_Var_Init(void);
void MAIN_COMM_Var_ResetStatus(void);

#endif
