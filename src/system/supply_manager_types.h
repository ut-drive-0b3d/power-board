#ifndef __SUPPLY_MANAGER_TYPES_H
#define __SUPPLY_MANAGER_TYPES_H

typedef enum {
  PSS__INIT = 0,       // aspetto che venga messo lo switch su 1
	PSS__CHECKING,       // controllo che la tensione sia stabile (carica lenta completata)
  PSS__STARTING,       // controllo che dopo aver chiuso il relay MAIN la V non sia scesa
  PSS__POWER_ON,       // SISTEMA PRONTO
  PSS__SHUTTING_DOWN,  // sistema in fase di spegnimento (STOP + SALVATAGGIO PARAMETRI)
  PSS__POWER_OFF,
} t_SupplyManagerStatus;

#endif
