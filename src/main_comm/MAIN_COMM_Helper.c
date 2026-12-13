#include "MAIN_COMM_Helper.h"
#include "MAIN_COMM_Var.h"
#include "MAIN_COMM_VarLegacy.h"
#include "SYSTEM_DATA.h"
#include "utils.h"

s32 MAIN_COMM_Helper_GetStatusAreaValue(u8 index)
{
	if (!SYSTEM_DATA.MagBoardFlags.LegacyMode)
		return MAIN_COMM_Var.status.aree[index].value;
	else
		return MAIN_COMM_VarLegacy.status.MagAree[index].area;
}

static s16 _calc_x(s16 center)
{
	return -(center - 195) * 2;
}

s16 MAIN_COMM_Helper_GetStatusAreaX(u8 index)
{
	s16 v;
	if (!SYSTEM_DATA.MagBoardFlags.LegacyMode)
		v = MAIN_COMM_Var.status.aree[index].center;
	else
		v = MAIN_COMM_VarLegacy.status.MagAree[index].center;
	return _calc_x(v);
}

u8 MAIN_COMM_Helper_IsRfidDetected(void)
{
  if (!SYSTEM_DATA.MagBoardFlags.LegacyMode)
    return MAIN_COMM_Var.status.flags.tag_valid;
  else
    return MAIN_COMM_VarLegacy_IsRfidDetected();
}

u8* MAIN_COMM_Helper_GetTagCode(void)
{
  if (!SYSTEM_DATA.MagBoardFlags.LegacyMode)
    return (u8*)&MAIN_COMM_Var.status.tag.code[0];
  else
    return (u8*)&MAIN_COMM_VarLegacy.status.TagCode[0];
}

u8 MAIN_COMM_Helper_GetZExtValue(void)
{
  s8 s[4], i;
  u16 tot = 0;
  
  if (SYSTEM_DATA.MagBoardFlags.LegacyMode) return 0;

  s[0] = MAIN_COMM_Var.status.zext.s1;
  s[1] = MAIN_COMM_Var.status.zext.s2;
  s[2] = MAIN_COMM_Var.status.zext.s3;
  s[3] = MAIN_COMM_Var.status.zext.s4;
  for (i = 0; i < 4; i++)
  {
    if (s[i] < 0) s[i] = 0;
    tot += s[i];
  }
  if (tot > 0xff) tot = 0xff;
  
  return (u8)tot;
}
