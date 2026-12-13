#include "dig_in_conf.h"
#include "dig_in_types.h"
#include "system.h"

/**************************************************************************************************

default_level: � lo stato di default dell'ingresso digitale.                             
  Se c'� collegato un pulsante normalmente aperto che chiude a GND allora il default � HIGH e
  il debounce counter inizia a contare se il circuito si chiude (se l'ingresso diventa LOW).
  Un bumper � normalmente chiuso, quindi il default � LOW e
  il debounce counter inizia a contare se il circuito si apre (se l'ingresso diventa HIGH)

button_manager: mi dice se la macchina a stati "stato pulsanti" � abilitata.
  Questa macchina a stati in genere va abilitata con i pulsanti e serve per determinare se
  - il pulsante � stato premuto (premuto per almeno 100ms e poi rilasciato);
  - il pulsante � stato premuto a lungo (premuto per almeno 2 secondi).
  Funziona solo per default_level = HIGH.
  
**************************************************************************************************/

const t_DIG_IN_GPIO DIG_IN_GPIO[_DIG_IN_COUNT_] = {
	{RCC_AHB1Periph_GPIOE, 	GPIOE, 			GPIO_Pin_2,  	GPIO_PuPd_NOPULL, DEFAULT_DEBOUNCE_TIME, LEVEL_HIGH, OFF},  // SENSOR_OC               
	{RCC_AHB1Periph_GPIOD, 	GPIOD, 			GPIO_Pin_12, 	GPIO_PuPd_NOPULL, DEFAULT_DEBOUNCE_TIME, LEVEL_HIGH, OFF},  // H_POWER_ST               
	{RCC_AHB1Periph_GPIOD, 	GPIOD, 			GPIO_Pin_15,	GPIO_PuPd_NOPULL, DEFAULT_DEBOUNCE_TIME, LEVEL_HIGH, OFF},  // H_SF               
	{0, 										PORT_NULL, 	0,  					GPIO_PuPd_NOPULL, DEFAULT_DEBOUNCE_TIME, LEVEL_HIGH, OFF},                
};
