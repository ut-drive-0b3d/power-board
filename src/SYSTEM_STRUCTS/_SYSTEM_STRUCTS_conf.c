#include "_SYSTEM_STRUCTS_conf.h"
#include "HW.h"

#if IS_BOOT == 0

#include "SYSTEM_DATA.h"
#include "Stats.h"
#include "EEvar.h"
#include "MAIN_COMM_Var.h"
#include "MAIN_COMM_VarLegacy.h"

// HOST_COMM IDs 4 and 10 are still read by legacy tools.
static u8 legacyWifiData[184];
static u32 legacyAudioData[10];

const t_SystemStruct SYSTEM_STRUCTS[] = {
  {   0, (u8 *)&SYSTEM_DATA,                 sizeof(SYSTEM_DATA),                  SYSTEM_DATA_Init,                   SYSTEM_DATA_Task1ms },
  {   1, (u8 *)&Stats,                       sizeof(Stats),                        Stats_Init,                         0 },
  {   2, (u8 *)&MAIN_COMM_VarLegacy.status,   sizeof(MAIN_COMM_VarLegacy.status),   MAIN_COMM_VarLegacy_ResetStatus,    0 },
  {   3, (u8 *)&MAIN_COMM_VarLegacy.mag,      sizeof(MAIN_COMM_VarLegacy.mag),      MAIN_COMM_VarLegacy_ResetMag,       0 },
  {   4, legacyWifiData,                     sizeof(legacyWifiData),               0,                                  0 },
  {   5, (u8 *)&HW,                          sizeof(HW),                           0,                                  0 },
  {   8, (u8 *)&MAIN_COMM_VarLegacy.settings, sizeof(MAIN_COMM_VarLegacy.settings), MAIN_COMM_VarLegacy_ResetSettings,  0 },
  {   9, (u8 *)&MAIN_COMM_Var,               sizeof(MAIN_COMM_Var),               MAIN_COMM_Var_Init,                 0 },
  {  10, (u8 *)legacyAudioData,              sizeof(legacyAudioData),              0,                                  0 },
  { 128, (u8 *)&EEvar,                       sizeof(EEvar),                        EEvar_Init,                         EEvar_Task1ms },
};

#else

const t_SystemStruct SYSTEM_STRUCTS[] = {
  { 5, (u8 *)&HW, sizeof(HW), HW_Init, 0 },
};

#endif

const u32 SYSTEM_STRUCTS_COUNT = sizeof(SYSTEM_STRUCTS) / sizeof(SYSTEM_STRUCTS[0]);
