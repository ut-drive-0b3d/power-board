#ifndef __APPL_DRIVE_TYPES_H
#define __APPL_DRIVE_TYPES_H

#include "system.h"

typedef enum {
  DRS__INIT = 0,
  DRS__RUN,
  DRS__PRE_TAG,
  DRS__TAG,
  DRS__TAG_HUB_MOVE,
  DRS__TAG_STOP_TIME,
  DRS__TAG_TURN,
  DRS__TAG_TURN_END,
  DRS__TAG_PAUSE_TIME,
  DRS__CALIB,
  DRS__TAG_ROLL_ON,
  DRS__TAG_TURN_OUT,
  DRS__PRE_STOP				= 80,
  DRS__STOP						= 81,
  DRS__OUTRANGE	  		= 90,  
} t_DriveStatus;

typedef enum {
  FRD__RIGHT = 0,
  FRD__LEFT
} t_ForkDir;  

typedef enum {
  SLOW_MODE__ZEXT               = 0,
  SLOW_MODE__WARNING_AREA       = 1,
  SLOW_MODE__RESTART            = 2,
  SLOW_MODE__BIG_AREA           = 3,
  SLOW_MODE__TWO_AREE           = 4,
  SLOW_MODE__FAR_FROM_ZERO      = 5,
  SLOW_MODE__TURN_TIME          = 6,  
  _SLOW_MODE_COUNT_,
  _SLOW_MODE_PROT_AREA_         = 0xfe,
  _SLOW_MODE_NONE_              = 0xff
} t_SlowMode;

typedef enum {
  STOP_COND__NONE                   = 0,
  STOP_COND__OUTRANGE               = 1,
  STOP_COND__TIMEOUT_TAG            = 2,
  STOP_COND__TIMEOUT_LOW_VOLTAGE    = 3,
  STOP_COND__USERSTOP               = 4,
  STOP_COND__LOW_BATT_NO_RECHARGE   = 5,
  STOP_COND__NO_STOP_TIME           = 6,
  STOP_COND__INIT                   = 7,
  STOP_COND__CALIB_ERROR            = 8,
	STOP_COND__ATTUATORE_ERROR				= 9,
  STOP_COND__PRE_TAG_AREA           = 10,
  STOP_COND__ZEXT                   = 11,
  STOP_COND__VERY_LOW_VOLTAGE       = 12,
  // Il valore 13 resta riservato nel protocollo HOST_COMM.
  _STOP_COND_COUNT_                 = 14
} t_StopCond;

typedef enum {
  CALIB_STATUS__TODO                      = 0,
  CALIB_STATUS__INIT,
  CALIB_STATUS__TURN_OUT,
  CALIB_STATUS__TURN_OUT_END,
  CALIB_STATUS__WAIT_SENSOR_AFTER_TURN,
  CALIB_STATUS__TURN_BACK,
  CALIB_STATUS__TURN_BACK_END,
  CALIB_STATUS__GO_FWD_1,
  CALIB_STATUS__GO_FWD_1_OUT,
  CALIB_STATUS__GO_FWD_1_END,
  CALIB_STATUS__WAIT_SENSOR_AFTER_FWD,
  CALIB_STATUS__GO_FWD_2,
  CALIB_STATUS__GO_FWD_2_END,
  CALIB_STATUS__DONE                      = 100,
  CALIB_STATUS__SKIP
} t_CalibStatus;

typedef enum {
  DOWNLOAD_TASK_STATUS__DISABLED = 0,
  DOWNLOAD_TASK_STATUS__WAIT,
  DOWNLOAD_TASK_STATUS__ENABLED  
} t_DownloadTaskStatus;

typedef union {
  u16 Raw;
  struct {
    u16 Start    : 1;
    u16 Stop     : 1;
    u16 HubDown  : 1;
    u16 HubUp    : 1;
    u16 ExtB1    : 1;
    u16 ExtB2    : 1;
    u16 Reserved : 10;
  } Bits;
} t_DriveUserFlags;

typedef struct {
  t_DriveStatus   DriveStatus;                //  0  stato corrente
  t_ForkDir       ForkDir;                    //  1  direzione da tenere sul tratto indicato
  s16             RunTargetDuty;              //  2 
  s16             Duty;                       //  4  duty applicato ai motori
  s16             Balance;                    //  6  balance applicato ai motori -> questi 2 vengono usati per calcolare i PWM
  u8              __free_BalancePidVars[12];  //  8
  t_DriveUserFlags UserFlags;                // 20  comandi scritti da HOST_COMM e consumati dallo scheduler
  s16             SensorPos;                  // 22
  u8              SensorOutRange;             // 24  deve rimanere a 1 per un po' prima di avere lo stop
  t_SlowMode      CurrentSlowMode;            // 25
  u8              BackTo0;                    // 26  a 1 quando deve tornare alla 0 saltando tutte le soste
  u8              DetectCart;                 // 27, non usato. Riservato per HOST_COMM.
  u16             __free1;                    // 28
  u16             TimerRunAfterZExt;          // 30
  u16             TimerSlowModeProtArea;      // 32
  u8              PowerLimit;                 // 34  byte 74 *** da 30 a 100 -> max potenza per la tratta corrente
  t_ActionValue   CalibRequestCmd;      	    // 35  se ACTION_VALUE -> l'agv deve fare la calibrazione al prossimo start
  u8              RemoteInputEnabled;         // 36  prima usati per comandi inviati in modalita' manuale
  t_DownloadTaskStatus DownloadTaskStatus;    // 37  se ... allora cerco su internet se disponibile un task
  u16             TimerStationCalibRequired;  // 38  in secondi, se arriva a 0 allora e' richiesta una calibrazione, reset ad ogni calibrazione eseguita
  u32             StopTime;                   // 40  in ms (tempo di sosta letto dal tag)
                                              //     se = 0 -> visualizzo "--"
                                              //     se > 0 -> visualizzo il numero con 1 decimale
                                              //     se = NO_STOP_TIME -> visualizzo "ripartenza manuale (push to go)"
  s8              DestinationId;              // 44
  s8              LastFoundStationId;         // 45
  s8              LastValidStationId;         // 46
  t_StopCond      StopCond;                   // 47
  u16             TimerRunWithoutTag;         // 48  se arrivo a 0 -> mi fermo, nessun tag trovato
  s16             MainArea;                   // 50  copio qui il valore dell'area individuata!
  u16             TimerSlowMode[_SLOW_MODE_COUNT_];
  u16             TimerRunAfterPreTagArea;
  s8              CurrentTurnTimeX05;
  t_CalibStatus   CalibStatus;
  s8              DestinationId2nd;           // id di destinazione di backup !!!
  s8              CurrentRollOnTimeX02;	
} t_DriveParams;

typedef struct {
  u8              ManualMode;
  u8              dummy0[3];
  s16             ManualTargetDuty;           // comandi inviati in modalita' manuale
  s16             ManualTargetBalance;        //
  u16             TimeoutCommand;
  u8              dummy1[6];
} t_ManualParams;

#endif
