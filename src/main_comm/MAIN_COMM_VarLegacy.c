#include "MAIN_COMM_VarLegacy.h"
#include "utils.h"

#define FLAG_BASE_SWITCH1    0
#define FLAG_BASE_SWITCH2    1
#define FLAG_BASE_SWITCH3    2
#define FLAG_BASE_SWITCH4    3
#define FLAG_RANGE_SWITCH1   4
#define FLAG_RANGE_SWITCH2   5
#define FLAG_RFID_DETECTED   6
#define FLAG_OUTRANGE        7

__IO t_MAIN_COMM_VarLegacy MAIN_COMM_VarLegacy;

void MAIN_COMM_VarLegacy_Init(void)
{
  struct_to_zero((u8*)&MAIN_COMM_VarLegacy, sizeof(t_MAIN_COMM_VarLegacy));
}

// ***

void MAIN_COMM_VarLegacy_ResetStatus(void)
{
  struct_to_zero((u8*)&MAIN_COMM_VarLegacy.status, sizeof(t_MAIN_COMM_StatusLegacy));
}

void MAIN_COMM_VarLegacy_ResetMag(void)
{
	struct_to_zero((u8*)&MAIN_COMM_VarLegacy.mag, sizeof(t_MAIN_COMM_MagLegacy));
}

void MAIN_COMM_VarLegacy_ResetSettings(void)
{
	struct_to_zero((u8*)&MAIN_COMM_VarLegacy.settings, sizeof(t_MAIN_COMM_SettingsLegacy));
}

// ***

static u8 _GetFlag(u16 flag)
{
  return (MAIN_COMM_VarLegacy.status.Flags & (1 << flag));
}

u8 MAIN_COMM_VarLegacy_IsRfidDetected(void)
{
  return _GetFlag(FLAG_RFID_DETECTED);
}
