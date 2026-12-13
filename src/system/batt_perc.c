#include "batt_perc.h"

typedef struct {
  u8 perc;
  u16 mV;
} t_BattPercTable;

const t_BattPercTable BATT_PERC[] = {
  {   0, 10500*2 },
  {  10, 11510*2 }, // 23.02
  {  20, 11660*2 }, // 23.32
  {  30, 11810*2 },
  {  40, 11950*2 },
  {  50, 12050*2 },
  {  60, 12150*2 },
  {  70, 12300*2 },
  {  80, 12500*2 },
  {  90, 12750*2 },
  { 100, 13000*2 },
};

#define BATT_PERC_NUM   11

static u8 _search(u16 mV)
{
  u8 i;
  for (i = 0; i < BATT_PERC_NUM; i++)
    if (mV < BATT_PERC[i].mV)
      return i;
  return BATT_PERC_NUM;
}

static u8 _interp(u8 i0, u8 i1, u16 mV)
{
  s32 x0 = BATT_PERC[i0].mV;
  s32 x1 = BATT_PERC[i1].mV;
  s32 x  = mV;

  s32 y0 = BATT_PERC[i0].perc;
  s32 y1 = BATT_PERC[i1].perc;
  s32 y;

  y  = (y1 - y0);
  y *= (x  - x0);
  y /= (x1 - x0);
  y +=  y0;

  return (u8)y;
}

static u8 _calc(u16 mV)
{
  u8 pos = _search(mV);
  if (pos == 0) return BATT_PERC[0].perc;
  if (pos == BATT_PERC_NUM) return BATT_PERC[BATT_PERC_NUM - 1].perc;
  return _interp(pos-1, pos, mV);
}

u8 BATT_PERC_Calc(u16 mV) 
{
  return _calc(mV);
}
