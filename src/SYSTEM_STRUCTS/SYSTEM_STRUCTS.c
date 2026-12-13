#include "_SYSTEM_STRUCTS_conf.h"

void SYSTEM_STRUCTS_Init(void)
{
  for (u32 i = 0; i < SYSTEM_STRUCTS_COUNT; i++)
  {
    if (SYSTEM_STRUCTS[i].init_f)
      SYSTEM_STRUCTS[i].init_f();
  }
}

void SYSTEM_STRUCTS_Task1ms(void)
{
  for (u32 i = 0; i < SYSTEM_STRUCTS_COUNT; i++)
  {
    if (SYSTEM_STRUCTS[i].per_f)
      SYSTEM_STRUCTS[i].per_f();
  }
}

const t_SystemStruct *SYSTEM_STRUCTS_FindById(u8 id)
{
  for (u32 i = 0; i < SYSTEM_STRUCTS_COUNT; i++)
  {
    if (SYSTEM_STRUCTS[i].id == id)
      return &SYSTEM_STRUCTS[i];
  }
  return 0;
}
