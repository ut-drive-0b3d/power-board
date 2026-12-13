#ifndef __MAIN_COMM_VARLEGACY_H
#define __MAIN_COMM_VARLEGACY_H

#include "basetypes.h"
#include "MAIN_COMM_StatusLegacy_Types.h"

// ***

#define MAG_ZEROS_NUM   40

typedef struct {
  s16 Zeros[MAG_ZEROS_NUM];
  s16 Th;
  s16 ThAdd;
  s16 Min;
  s16 Max;  
} t_MAIN_COMM_MagLegacy; // t_MAGvar

typedef struct {
	s16 UserCorrection[MAG_ZEROS_NUM];
	u8  MagToSkipFromBegin; 						
	u8  MagToSkipFromEnd; 								
	u8  kFilterCenter;											
	u8  kFilterExternal;			
} t_MAIN_COMM_SettingsLegacy; // t_MAGsettings

// ***

typedef struct {
  t_MAIN_COMM_StatusLegacy 		status;
	t_MAIN_COMM_MagLegacy				mag;
	t_MAIN_COMM_SettingsLegacy	settings;
} t_MAIN_COMM_VarLegacy;

// ***

extern __IO t_MAIN_COMM_VarLegacy MAIN_COMM_VarLegacy;

void MAIN_COMM_VarLegacy_Init(void);

void MAIN_COMM_VarLegacy_ResetStatus(void);
void MAIN_COMM_VarLegacy_ResetMag(void);
void MAIN_COMM_VarLegacy_ResetSettings(void);

u8   MAIN_COMM_VarLegacy_IsRfidDetected(void);

#endif
