#ifndef __EXT_BUZZER_IF_H
#define __EXT_BUZZER_IF_H	

#include "HW.h"
#include "SYSTEM_DATA.h"

// input
#define _TEST_CMD           SYSTEM_DATA.ExtBuzzerCmd.Test // se 1 -> attiva l'uscita (da usare solo per test), l'utente lo rimette a 0
#define _TRIGGER_STOP_CMD   SYSTEM_DATA.ExtBuzzerCmd.TriggerStop // se 1 -> ferma il buzzer, poi viene rimesso a 0

// variabili di stato, intermedie in sola lettura
#define _MODE_VAR   SYSTEM_DATA.ExtBuzzerMode
#define _TIME_VAR   SYSTEM_DATA.ExtBuzzerTime

// output
#define _ON()   HW.DIG_OUT.CMD_OUT2 = 1
#define _OFF()  HW.DIG_OUT.CMD_OUT2 = 0

#endif
