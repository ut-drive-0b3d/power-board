#ifndef __SYSTEM_DATA_TYPES_H
#define __SYSTEM_DATA_TYPES_H

#include "system.h"
#include "supply_manager_types.h"
#include "appl_types.h"
#include "appl_drive_types.h"
#include "ext_buzzer_types.h"
#include "pid_regulators_types.h"
#include "buzzer_types.h"
#include "laser_types.h"
#include "time_manager_types.h"
#include "motors_types.h"
#include "hub_motor_types.h"
#include "MAIN_COMM_Status_Types.h"
#include "EEvar_types.h"

// attenzione agli offset !!!
// devo essere a coppie di WORD !!!!!!!! [4 byte]

typedef struct {
  u16 Main;   // mV
  u16 Laser;  // mV
  u16 Motors; // mV
} t_PowerSupplies;

typedef struct {
  t_LEVEL IO;
  t_LEVEL OSSD1;
  t_LEVEL OSSD2;
  t_LEVEL EDM;
} t_AnalogLevels;

typedef struct { 
  u8 ReadZeros:1; // attenzione !!! i sw pc vecchi scrivono tutto il byte !!!
  u8 LegacyMode:1;    
  u8 PowerOff:1;	    
  u8 CommTimeout:1;  
  u8 GetParamsCompleted:1;
  u8 SetParamsCompleted:1;
  u8 _pad:2;  
} t_MagBoardFlags;

typedef enum {
  MAG_BOARD_STATE__ReadStatus     = 0,
  MAG_BOARD_STATE__UpdateOffset   = 1, // i sw vecchi settano direttamente questo stato (per far partire la calibrazione)
  MAG_BOARD_STATE__SaveParams     = 2,
  MAG_BOARD_STATE__WriteSettingsLegacy,
  MAG_BOARD_STATE__WriteUserCorrectionLegacy,
	MAG_BOARD_STATE__SendCmdInfo,
  MAG_BOARD_STATE__SendCmdGetParamsSys,
  MAG_BOARD_STATE__SendCmdSetParamsSys,
  MAG_BOARD_STATE__SendCmdGetParamsPosx,
  MAG_BOARD_STATE__SendCmdSetParamsPosx,
  MAG_BOARD_STATE__SendCmdGetParamsMagUser,	
  MAG_BOARD_STATE__SendCmdSetParamsMagUser,	
  _MAG_BOARD_STATE_COUNT_
} t_MagBoardState;

typedef struct {  
  u8 SaveParams:1; // attenzione: i sw pc vecchi scrivono qui !!!
  u8 GetParams:1;
  u8 SetParams:1;
  u8 UpdateOffset:1; // settare questo bit per far partire la calibrazione
  u8 _pad0:4;
	u8 WriteSettingsLegacy;
	u8 WriteUserCorrectionLegacy;   
  u8 _pad1;
} t_MagBoardCmd; // 4 byte

typedef struct {
	u8 Test:1;
  u8 TriggerStop:1;
  u8 __free:6;
} t_ExtBuzzerCmd;

// ************************************************************
// ************************************************************
// ************************************************************

typedef struct {
  u8 DualDrive : 1;
  u8 AudioPlayer : 1;
  u8 DownloadableTask : 1;
  u8 ExtBuzzer : 1;
  u8 ExtRoller : 1;
  u8 _free0 : 3;
  u8 _free_features[3];
} SysFeature_t;

typedef struct {
  u16                   BoardTemp;                // 0   in decimi di grado [degC x 10]
  t_PowerSupplies       PowerSupplies;            // 2   
  t_AnalogLevels        AnalogLevels;             // 8
  u8                    RtcLowVoltageStatusValue; // 12   questa e' una copia della variabile nella RAM di backup
  u8                    RtcLowVoltageStatusReset; // 13   flag per resettare la var nella RAM di backup
  u16                   CalculatedRecipeCrc16;    // 14, campo riservato nel layout HOST_COMM

  u16                   TimerBigArea;             // 16   se arrivo a 0 -> big area
  u16                   TimerOutRange;            // 18   se arrivo a 0 -> OUT RANGE confermato
  
  u16                   TimerFarFromZero;         // 20   se arrivo a 0 -> sono lontano dal centro
  u16                   TimerTwoAree;             // 22   se arrivo a 0 -> sto vedendo 2 aree

  u16                   TimerPreMagArea;          // 24   se arrivo a 0 -> ho visto l'area che mi manda in stop se non trovo un tag entro un certo tempo  
  u16                   TimerResetSensorBar;      // 26

  t_MAIN_COMM_Status_Flags 
                        MainCommStatusFlags;      // 28   
  u8                    ZExtValue;                // 29
  u8                    BattPerc;                 // 30
  u8                    __free_1;                 // 31

  u8                    __free_2;                 // 32
  u8                    __free_3;                 // 33
  u8                    __free_4;                 // 34
  u8                    TimerVoltage;             // 35   in secondi, quanto manca prima di uscire dalla condizione "charging"  

  u16                   ShutDownDelay;            // 36   in centesimi di secondo
  t_SupplyManagerStatus SupplyManagerStatus;      // 38
  t_ApplStatus          ApplStatus;               // 39
  t_DriveParams         DriveParams;              // 40
  t_LaserStatus        	LaserStatus;
  t_LocalTime           LocalTime;      
  t_ActionValue         WriteUtcTimeToRtc;
  t_BuzzerMode          BuzzerMode;
  u16                   BuzzerTime;      
  t_ExtBuzzerMode       ExtBuzzerMode;  
  t_ExtBuzzerCmd        ExtBuzzerCmd;
  u16                   ExtBuzzerTime;        
  t_MagBoardState       MagBoardState;            // 140 -- prima solo MagSensorsUpdateOffset
  t_MagBoardFlags       MagBoardFlags;            // 141 -- prima solo MagSensorsReadZeros      
  t_SaveValue           SaveParamsFlag;           // 142
  u8                    _reserved143;             // 143      
  u16                   ADC_Supply;               // 144 -- tensione di alimentazione 3.3V -> usato nelle conversioni dell'ADC      
  u8                   	StandbyModeLeaveCommand;  // 146
  u8                    StandbyModeActivated;     // 147      
  t_ManualParams        ManualParams;             // 148 + 16
  u8                    ResetEcuFlag;             // 164
  t_ActionValue         RtcRegisterReset;         // 165 -- prima: MagBoardFlags
  t_ActionValue         ForceApplDriveStartWhenReady; 
                                                  // 166
  u8                    LastReceivedTagCode[TAGCODE_SIZE]; 
                                                  // 167 + 5
  u32                   TimerStandBy;             // 172 
  t_MagBoardCmd         MagBoardCmd;              // 176 + 4
  t_Motors              Motors;                   // 180 + 48
  t_PidVars             DriveBalancePidVars;      // 228 + 32
  t_HubMotorVar         HubMotorVar;              // 260 + 16
  u8                    _reserved276[200];        // 276 + 200, layout HOST_COMM
  u32                   UTCseconds;               // 476 + 4
  u32                   EEvarCRC32;               // 480 + 4
  SysFeature_t          SysFeature;               // 484 + 4
  u8                    _reserved488[16];       // 488 + 16
    
} t_SYSTEM_DATA; 


#endif
