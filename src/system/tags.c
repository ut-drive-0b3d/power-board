#include "tags.h"
#include "SYSTEM_DATA.h"
#include "EEvar.h"
#include "rtc_register.h"

#define _INFOS   EEvar.Stations

#define _RECHARGE_ID          0
#define _RECHARGE_ID_BACKUP   100

// ************************************************************************************************

P_EE_StationInfo2 TAGS_Items(u8 index)
{
  return &_INFOS[index];
}

static u8 _cmp_tag_code(u8 *t1, u8 *t2)
{
  u8 i;
  for (i = 0; i < TAGCODE_SIZE; i++)
    if (t1[i] != t2[i]) 
      return 0;
  return 1;
}

// ************************************************************************************************

u8 TAGS_IsRechargeId(s8 id)
{
  if (id == -1)                   return 0; // questo forse non serve ... (lo lascio per non impattare troppo sul codice)
  if (id == _RECHARGE_ID)         return 1;
  if (id == _RECHARGE_ID_BACKUP)  return 1;
  return 0;
}

u8 TAGS_HasRecharge(void)
{
  s8 i;
  i = TAGS_SearchId(_RECHARGE_ID);
  if (i != -1) return 1;
  i = TAGS_SearchId(_RECHARGE_ID_BACKUP);
  if (i != -1) return 1;
  return 0;  
}

// ritorna l'indice della stazione
// -1 se non la trova
s8 TAGS_SearchId(s8 id)
{
  u8 i;
  if (id == -1) return -1;
  for (i = 0; i < NUM_STATIONS_2; i++)
    if (_INFOS[i].Enable)
      if (_INFOS[i].StationId == id)
        return i;
  return -1;
}

// ritorna l'indice della stazione
// -1 se non la trova
s8 TAGS_SearchLastTagCode(void)
{
	u8 last_tag_code[TAGCODE_SIZE];	
  RTC_REGISTER_Get_LastValidTagCode(last_tag_code);
	return TAGS_SearchTagCode(last_tag_code);
}

// ritorna l'indice della stazione
// -1 se non la trova
s8 TAGS_SearchTagCode(u8 *tag_code)
{
  u8 i, j;
  for (i = 0; i < NUM_STATIONS_2; i++)
  {
    if (_INFOS[i].Enable)
    {
      for (j = 0; j < TAGCODE_NUM; j++)
      {
        if (_cmp_tag_code((u8*)&_INFOS[i].TagCodes[TAGCODE_SIZE * j], tag_code))
          return i;
      }
    }
  }
  return -1;
}
