#ifndef __LASER_IF_H
#define __LASER_IF_H	

#include "HW.h"
#include "SYSTEM_DATA.h"
#include "spi_mux.h"

// CART_CONFIRM (PA3) pilota B2, mantenuto a 0 dal firmware.
// B1 (CART_SENSOR) arriva direttamente allo scanner.
// Con la configurazione complementare documentata, B1=1 e B2=0 selezionano
// il campo grande. Due ingressi allo stesso livello indicano un errore.

// input, check per controllare lo stato delle aree
#define _LASER_IS_PROT_AREA()       (SpiMuxStatus.IN24_4 == 0) /* cavo arancio */
#define _LASER_IS_WARN_AREA()       (SpiMuxStatus.IN24_3 == 0) /* cavo grigio */

// comandi per accendere e spegnere il laser
#define _LASER_POWER_ON()           HW.DIG_OUT.POWER_LASER = 1
#define _LASER_POWER_OFF()          HW.DIG_OUT.POWER_LASER = 0

// aggiungere gestione di
//   POWER_LASER_STATUS -> pin di stato alim laser (ST su high-side BTS452)
//   SYSTEM_DATA.PowerSupplies.Laser
//   SYSTEM_DATA.AnalogLevels.OSSD1
//   SYSTEM_DATA.AnalogLevels.OSSD2
//   SYSTEM_DATA.AnalogLevels.EDM

#endif
