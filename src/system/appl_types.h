#ifndef __APPL_TYPES_H
#define __APPL_TYPES_H	

typedef enum {
  APS__INIT = 0,
	APS__STARTING,
  APS__READY,
	APS__MANUAL_MODE,
	APS__CHARGING,
  APS__STOPPING,
	APS__OFF,
	APS__STANDBY
} t_ApplStatus;

#endif
