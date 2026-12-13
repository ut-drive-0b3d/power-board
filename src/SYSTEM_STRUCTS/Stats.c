#include "Stats.h"

__attribute__ ((section (".section_stats"))) t_Stats Stats;

void Stats_Init(void)
{
    u16 i;  
    u8 *p = (U8*)&Stats;
    for (i = 0; i < sizeof(Stats); i++) 
    {				
        p[i] = 0;                    
    }
}
