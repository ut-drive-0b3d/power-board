#ifndef __TAGS_H
#define __TAGS_H	

#include "EEvar.h"
#include "system.h"

P_EE_StationInfo2 TAGS_Items(u8 index);

u8   TAGS_IsRechargeId(s8 id);
u8   TAGS_HasRecharge(void);
s8   TAGS_SearchId(s8 id);
s8   TAGS_SearchLastTagCode(void);
s8   TAGS_SearchTagCode(u8 *tag_code);

#endif
