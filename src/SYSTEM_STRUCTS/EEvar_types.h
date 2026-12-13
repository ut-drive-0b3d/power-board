#ifndef __EEVAR_TYPES_H
#define __EEVAR_TYPES_H

#include "system.h"
#include "appl_drive_types.h"
#include "ext_buzzer_types.h"
#include "laser_types.h"
#include "motors_types.h"
#include "time_manager_types.h"
#include "pid_regulators_types.h"
 
// ************************************************************
// ************************************************************
// ************************************************************

typedef enum {
  HBM__NONE = 0,
  HBM__UP,
  HBM__DOWN  
} t_HubMove;

typedef enum {
  CLM__TURN = 0,
  CLM__FWD
} t_CalibMode;

typedef enum {
  PLAY_MODE__KeepPrev,      // non manda nessun nuovo messaggio, se stava suonando lo lascia fare, come il contrario
  PLAY_MODE__Stop,          // manda il comando di stop
  PLAY_MODE__PlayCode,      // manda il codice della canzone da riprodurre
  _PLAY_MODE_COUNT_
} t_PlayMode;

typedef struct {
  t_PlayMode PlayMode:2;    // default: KeepPrev !!!
  u8 Repeat:6;              // numero di ripetizioni, da 1 a 50; se 0 -> repeat forever, default: 1  
  u8 Code:7;                // numero della canzone da mandare in play, da 1 a 100; Code = 0 -> non valido
  u8 SilenceAfterStart:1;   // se 1 -> ferma l'audio dopo la ripartenza, default: 0
} t_EE_StationAudio, *P_EE_StationAudio;

// ************************************************************
// ************************************************************
// ************************************************************

typedef struct {
/*b0*/  u8              StationId:7;                // numero per l'utente da associare al tag (in modo da riconoscere la stazione)
        u8              Enable:1;                   // se 0 tutto il resto viene ignorato
/*b1*/  u8              __free0:1;       
        t_ForkDir       ForkDir:1;                  // operazione al bivio, con 0 tiene la destra
        t_HubMove       HubMove:2;                  // 3 opzioni (none, up, down)
        u8              ExecCalib:1;                // se impostato allora devo fare la calibrazione quando arrivo a questa stazione
        t_CalibMode     CalibMode:1;                // tipo di calibrazione da eseguire
        u8              DetectCart:1;               // Non usato. Bit riservato nel layout EEPROM.
        u8              EvalAlways:1;               // se 1 -> questa stazione viene fatta sempre, anche se non è una destinazione prevista; da usare in caso di errore, se ne salta una e perde i rif comunque questa la fa sempre
/*b2*/  u8              RemoteInputEnabled:1;       // se questo flag e' a 1 allora posso processare input da remote
        u8              DownloadTask:1;             // se 1 -> controllo sul web se esiste un task da eseguire
        u8              DoNotOverwriteIfDownload:1; // se 1 -> non sovrascrivo queste info dopo il download
        u8              __free1:5;
/*b3*/  t_ExtBuzzerMode ExtBuzzerModeOnStop:3;      // max 8 possibili modi        
        u8              ExtBuzzerTimeOnStopX2:5;    // in multipli di 2 sec (esempio: se 1 -> 2 sec di suono), se >= 60 allora suona sempre; questo solo perchè EXT_BUZZER_SetMode prevede un u16 e il tempo in ms; se cambia la f posso avere anche valori maggiori (adesso max 65534ms)
/*b4*/  u8              TagCodes[ TAGCODE_SIZE * TAGCODE_NUM ];    
/*b24*/ t_EE_StationAudio Audio;
/*b26*/ u8              __free2;
/*b27*/ u8              __free3;
/*b28*/ u8              PowerLimit;                 // in multipli di 1, range valido da 30% a 100%, per limitare la massima potenza in RUN
/*b29*/ s8              DestinationId;              // id di destinazione (tag da cercare sul percorso che mi definisce la prox fermata); -1 = nessuna destinazione, continua il percorso
/*b30*/ s8              DestinationId2nd;           // secondo id di destinazione (backup, nel caso in cui non trovi il primo)
/*b31*/ u8              StopTimeX2;                 // in multipli di 2 sec (esempio: se 1 -> 2 sec di stop), se >= 500 allora ripartenza manuale
/*b32*/ s8              TurnTimeX05;                // res 0.5 secondi (esempio: se 1 -> 0.5 sec di rotazione cw); da -25.0 (ccw) a +25.0 (cw); se 0 -> no turn
/*b33*/ s8              RollOnTimeX02;              // res 0.2 secondi (esempio: se 1 -> 0.2 sec di rotazione cw); come sopra, se 0 -> no roll
/*b34*/ u8              __free_end0[2];
/*b36*/ u8              __free_end1[4];
} t_EE_StationInfo2, *P_EE_StationInfo2;            // TOTALE: 40 byte

extern const u16 STATION_INFO_2_SIZE;
#define NUM_STATIONS_2 48 // --> totale 1920 byte (che è un multiplo di 128, comodo per i trasferimenti)

typedef struct {
  u8 Enabled:1;         // flag globale, solo se impostato allora vengono chiamati i metodi di audio player
  u8 PlayInRun:1;       // fa partire l'audio quando viene dato start all'agv    
  u8 PlayInProtArea:1;  // fa partire l'audio quando trova qualcuno in area prot
  u8 PlayInWarnArea:1;
  u8 _dummy0:4;
  u8 RunCode:4;         // se 0 -> allora ripete le canzoni in loop
                        // altrimenti esegue solo il numero della canzone indicato (da 1 a 10)  
  u8 _dummy1:4;
  u8 _dummy2[2];
} t_EE_AudioPlayer; // 4 byte 

typedef struct {
  u16 duty;
  u16 time;
} t_DutyParam, *P_DutyParam;

typedef struct {
  t_DutyParam ZExt;           // zext 
  t_DutyParam WarnArea;       // warning area
  t_DutyParam Restart;        // restart
  t_DutyParam BigArea;        // big area
  t_DutyParam TwoAree;        // bivi
  t_DutyParam FarFromZero;    // curve strette
  t_DutyParam TurnTime;       // turn time --- tenere basso, viene rinfrescato ad ogni loop
} t_DutyParams;

typedef enum {
  POWER_ON_CALIB__EVERY_TIME = 0, // faccio la calibrazione tutte le volte che accendo l'agv (al primo run)
  POWER_ON_CALIB__ON_CMD = 0xA5   // (165) faccio la calibrazione solo se setto il flag dedicato
} t_PowerOnCalib;

// ************************************************************************************************

typedef enum {
  CALIB_BUTTON__BIG_LONG_PRESS = 0,
  CALIB_BUTTON__SMALL_LONG_PRESS,  
  CALIB_BUTTON__DISABLED = 0xff,
} t_CalibButton;

#define RECIPE_NAME_SIZE   32

// ***

typedef struct {
  u8 en;
  s8 dest;
} t_ExtButton;

typedef struct {
  t_ExtButton b1; // --> MUX_IN_ExtButton1_Pressed
  t_ExtButton b2; // --> MUX_IN_ExtButton2_Pressed
  t_ExtButton virtual_b[4];
} t_ExtButtons; // 2 + 2 + 2 * 4 = 12 bytes




// SERIAL_NUMBER: 
// 01E8040 consegnato a DEWALT (nel 2015)
// 00F5160 consegnato a SNAPON (nel 2016)
// 02E8160 in test --> RIMOSSO, DI SCHEDE HANDMADE NE RESTA SOLO UNA COME RICAMBIO PER DEWALT
// 03G0090 xxxxxxx ... vedi sotto !!! --> CONSEGNATO A SNAPON, SECONDO AGV
// 03G9180 consegnato a FALCONI (modello 2016 aggiornato, elettronica seeed) -- MOT LENTI
// 03I4020 nuovo per FALCONI 2 -- MOT LENTI
// 03I4021 nuovo per FALCONI 3 -- MOT LENTI
// 04I4180 nuovo per FALCONI 4 -- MOT STD
// 05IA210 doppio attuatore con rulli per kimatic
typedef struct {

  u8                dummy_begin[8];                     //    0  
  u16               FastTargetDuty;                     //    8  
  t_DutyParams      RunTargetDutyParams;                //   10  
  t_EE_AudioPlayer  AudioPlayer;                        //   38
  u8                HubMotorDownDuty;                   //   42 - attuatore, duty per scendere (da moltiplicare per 10)
  u8                HubMotorUpDuty;                     //   43 - attuatore, duty per salire (da moltiplicare per 10)
  u8                HubMotorStartDuty;                  //   44 - attuatore, duty di partenza
  u8                HubMotorDutyIncPerSec;              //   45 - attuatore, di quanto sale il duty al secondo per arrivare a DownDuty o UpDuty
  u8                dummy_slow_duty[18];                //   46
  
  u8                SerialNumber[SERIAL_NUMBER_SIZE];   //   64 - b0, b1:   modello, variante o personalizzazione 
                                                        //                  00 = modello 2015 + batt 70Ah e scheda "seeed" (SNAPON)
                                                        //                  01 = modello 2015 + batt removibili e scheda "hand made" (DEWALT)
                                                        //                  02 = modello 2016 + batt 70Ah e scheda "hand made"
                                                        //                  03 = modello 2016 + batt 70Ah e scheda "seeed"
                                                        //        b2:             anni dal 2010 in lettera (A = 2011, B = 2012 ..., G = 2017, H = 2018)
                                                        //        b3:             mesi da gennaio in numero + lettera (0 = gen, 1 = feb ... A = nov, B = dic)
                                                        //        b4, b5:     giorno del mese di produzione
                                                        //        b6:             progressivo (0..9 e poi A..Z)
                                                        //        b7:         terminatore di stringa
  t_PowerOnCalib    PowerOnCalib;                       //   72 - flag che mi dice quando fare la calibrazione
  u8                __free_LaserEvalAree;               //   73 
  s8                CalibFwdBalance;                    //   74 - da -100 a +100, poi viene moltiplicato X2, e' il balance che applico quando faccio la calib in FWD, default 0
  u8                BUZZER_EN;                          //   75                                                                  
  s32               ValidMagAreaTh;                     //   76 - TODO: trasformare in s16 !!!
  s32               BigMagAreaTh;                       //   80 - TODO: trasformare in s16 !!!
  u16               HubMotorMoveTimeout;                //   84 - ms di movimentazione massimo dell'attuatore (all'inizio era 6500, poi lavorando al 50% è stato raddoppiato)
                                                        //        se per caso non raggiunge il fine corsa allora questo parametro mi ferma cmq il movimento
  u16               VeryLowVoltageTh;                   //   86 - sotto questa soglia non parte neanche
  s8                BalanceOffset;                      //   88 - offset per centrare il carrello
                                                        //        abbiamo visto che i motori invecchiando non tirano + allo stesso modo !!!
  u8                __free_MotorsBtnMode;               //   89 - non usato, era stato pensato per selezionare single o full bridge; full non disponibile, solo avanti
  s8                CalibTurnTime;                      //   90 - come per TurnTime, decimi di secondo che devo girare in calibrazione                                                          
  u8                CalibTurnPower;                     //   91 - potenza da applicare ai motori durante la calib in turn mode (da 20 a 100, va moltiplicato per 1000)
  u8                CalibFwdTime;                       //   92 - in decimi di secondo, mi dice per quanto tempo devo avanzare quando faccio la calibrazione in FWD (solo positivo)
  u8                CalibFwdPower;                      //   93 - potenza da applicare ai motori durante la calib in fwd mode (da 20 a 100, va moltiplicato per 1000)
  u16               StationCalibRequiredReloadTime;     //   94 - in secondi (se 0 -> deve essere eseguita tutte le volte che in una stazione ho settato calib)
  t_CalibButton     CalibButton;                        //   96 - mi dice che tasto usare per fare la calib manuale
  u8                dummy_tag_code3;                    //   97                                                        
  u16               FullPowerVoltageTh;                 //   98 - a questa tensione si applica il 100%
                                                        //        di quanto indicato in FastTargetDuty
                                                        //        se la tensione è più alta allora calo in proporzione
                                                        //        se è più bassa -> applico il valore indicato in FastTargetDuty
                                                        //        stesso discorso per PowerLimit delle Stations                                                      
  u16               LowVoltageTh;                       //  100 - soglia sotto la quale è scarico
  s16               PreTagMagAreaTh;                    //  102 - soglia di banda mag per riconoscere la quadrupla banda, per fermarmi cmq anche se non trovo il tag
  u8                MaxRunTimeAfterPreTagArea;          //  104 - in secondi, per quanto tempo vado avanti dopo che ho trovato la quadrupla banda senza aver trovato il tag
                                                        //        max 60 secondi
  u8                MaxRunTimeAfterZExtX01;             //  105 - in decimi di secondo, quanto vado avanti al max dopo aver trovato l'ext area
  u8                ProtAreaTimerReloadX01;             //  106 - in decimi di secondo, per quanto sto fermo ancora dopo che sono uscito dalla prot area
  u8                ZExtValueTh;                        //  107 - 
  u16               MaxRunTimeWithoutTag;               //  108 - in secondi
  u16               dummy_TimerSendLogReload;           //  110 - in secondi      
  s16               DriveForkShift;                     //  112 - valore da sommare a POS per favorire l'esecuzione del bivio
                                                        //        tipico 100 (sposta il centro ai bivi di circa 10cm)
  u16               AttuatoreThOverCurrent;             //  114 - soglia sovracorrente su attuatore
  u16               AttuatoreThWorkCurrent;             //  116 - soglia corrente di lavoro su attuatore
  u16               AttuatoreOverCurrentReloadTime;     //  118
  u16               AttuatoreWorkCurrentReloadTime;     //  120
  u16               TimerStandByReloadValue;            //  122 - in secondi  
  u8                __free__MotorsCurrentVectors[32];   //  124 - 32 byte  
  u8                RecipeName[RECIPE_NAME_SIZE];       //  156
  u8                dummy_bytes1[4];                    //  188  
  t_EE_WorkDay      WorkDay;                            //  192 *** TENERE FISSO QUESTO OFFSET ***  
  u32               DownloadedTaskId;                   //  228
  u32               TaskDownloadedAt;                   //  232
  u16               DownloadedRecipeCrc16;              //  236
  u8                MotorsConfig_SwapLeftAndRight;      //  238 -> 0: standard; 1: applica lo swap
  u8                MotorsConfig_ReverseDirection;      //  239 -> 0: stadanrd; 1: applica il reverse
  t_ExtButtons      ExtButtons;                         //  240
  u8                dummy_bytes2[4];                    //  252
  u8                _reserved256[256];                 //  256..511, layout EEPROM
  t_PidParams       DriveBalancePidParams;              //  512 *** [196 byte]
  u8                _reserved708[572];                 //  708..1279, layout EEPROM
  u8                __free__BalancePidParams[88];       // 1280 + 88
  u8                __free__pid[40];                    // 1368 + 40
  t_EE_StationInfo2 Stations[NUM_STATIONS_2];           // 1408 *** NUOVO INDIRIZZO DI STATIONS *** [size: 1920 byte]
  u8                _reserved3328[240];                // 3328..3567, layout EEPROM
                                                        // 3568 (TOTAL BYTES)
} t_EEvar; 

#endif
