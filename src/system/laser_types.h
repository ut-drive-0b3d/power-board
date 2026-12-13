#ifndef __LASER_TYPES_H
#define __LASER_TYPES_H	

#include "basetypes.h"

typedef struct {
	u8 ProtectedAreaDetected; 
	u8 WarningAreaDetected; // i primi 2 li devo tenere cosi' per compatibilita' con il tool pc
	u8 PowerSupplyEnabled:1;
	u8 _free0:7;
	u8 _free1; // Non usato. Riservato per HOST_COMM.
} t_LaserStatus;

#endif
