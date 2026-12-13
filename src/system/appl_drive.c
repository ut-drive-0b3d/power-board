#include "appl_drive.h"
#include "appl_drive_run.h"
#include "appl_drive_target_duty.h"
#include "appl_drive_manual.h"
#include "appl_pos.h"
#include "appl_drive_button.h"
#include "system.h"
#include "SYSTEM_DATA.h"
#include "utils.h"
#include "tags.h"
#include "Stats.h"
#include "buzzer.h"
#include "ext_buzzer.h"
#include "dig_in.h"
#include "HW.h"
#include "leds.h"
#include "spi_mux.h"
#include "rtc_register.h"
#include "appl_hub.h"
#include "MAIN_COMM_Helper.h"
#include "laser.h"
#include "time_manager.h"
#include "supply_manager.h"
 
// ************************************************************************************************
// ************************************************************************************************
// ************************************************************************************************

#define RESTART_DELAY_AFTER_SENSOR_BAR_RESET   2500

#define TIMER_IGNORE_TAG_RELOAD           4000
#define TIMER_RUN_IN_LOW_VOLTAGE_RELOAD   60000*15    // 15 minuti

#define _APS                SYSTEM_DATA.ApplStatus
#define _P                  SYSTEM_DATA.DriveParams
#define _DRS                _P.DriveStatus
                            
static P_EE_StationInfo2    _S;

// ************************************************************************************************

static void _reset_stations_drive_params(void)
{
  _P.LastValidStationId   = -1;
  _P.DestinationId        = -1;
  _P.DestinationId2nd     = -1;
  _P.ForkDir              = FRD__RIGHT;
  _P.PowerLimit           = 100;
  _P.RemoteInputEnabled   = 1;
  _P.DetectCart           = 0;
  _P.DownloadTaskStatus   = DOWNLOAD_TASK_STATUS__DISABLED;
}

#define _SKIP_DOWNLOAD_TASK__FALSE  0
#define _SKIP_DOWNLOAD_TASK__TRUE   1
static void _set_stations_drive_params(u8 skip_download_task)
{
  _P.LastValidStationId   = _S->StationId;
  _P.DestinationId        = _S->DestinationId;
  _P.DestinationId2nd     = _S->DestinationId2nd;
  _P.ForkDir              = _S->ForkDir;
  _P.PowerLimit           = (_S->PowerLimit < 30) ? 30 : _S->PowerLimit;
  _P.RemoteInputEnabled   = _S->RemoteInputEnabled;
  _P.DetectCart           = 0; // Campo riservato, non usato.

  if (skip_download_task)
  {
    _P.DownloadTaskStatus  = DOWNLOAD_TASK_STATUS__DISABLED;
  }
  else if (!_S->DownloadTask)
  {
    _P.DownloadTaskStatus  = DOWNLOAD_TASK_STATUS__DISABLED;
  }
  else
  {
    _P.DownloadTaskStatus  = DOWNLOAD_TASK_STATUS__WAIT;
  }
}

// ************************************************************************************************

static u16 _timer = 0;
static u16 _timeout_calib = 0;
static u16 _timer_calib = 0;
static u16 _timer_ignore_tag = 0;
static u16 _timer_ignore_outrange = 0;
static u32 _timer_run_in_low_voltage = 0;

static u8 _low_voltage_detected = 0;
static t_CalibMode _calib_mode = CLM__TURN;

// ************************************************************************************************
// ************************************************************************************************
// ************************************************************************************************

static void _do_calib(void)
{
  _P.TimerStationCalibRequired = EEvar.StationCalibRequiredReloadTime;
  // invia il cmd alla mag board per eseguire la calibrazione
  SYSTEM_DATA_Set_MagBoardCmd_UpdateOffset();
}

// ************************************************************************************************
// ************************************************************************************************
// ************************************************************************************************

void APPL_DRIVE_Reset(void)
{
  _timer = 500;  
  _timer_run_in_low_voltage = 0;  
  _timer_ignore_outrange = 0;
  _P.TimerRunWithoutTag = 0;    
  _DRS = DRS__INIT;  
  APPL_DRIVE_BUTTON_Reset();  
  APPL_DRIVE_TARGET_DUTY_Init();    
  _low_voltage_detected = 0;
}

void APPL_DRIVE_Init(void)
{
  s8 index;
  
  // impostare una attesa abbastanza lunga !!!
  // altrimenti potrei avere il flag di outrange non ancora settato (devono passare circa 2sec)
  // di conseguenza mi va in run anche se sono fuori dalla banda
  // il tempo all'avvio in realta' e' molto + lungo in quanto ho tutto il power-on da completare
  // questo discorso vale + che altro con la discovery dove la fase di carica dei cond e' skippata
  _timer = 2500;
  _timer_run_in_low_voltage = 0;  
  _timer_ignore_outrange = 0;
  _P.TimerRunWithoutTag = 0;  
  _DRS = DRS__INIT;  

  APPL_DRIVE_RUN_Init();
  APPL_DRIVE_BUTTON_Init();  
  
  index = TAGS_SearchLastTagCode(); 
  if (index == -1)
  {
    _reset_stations_drive_params();
  }
  else
  {
    _S = TAGS_Items(index);
    _set_stations_drive_params(_SKIP_DOWNLOAD_TASK__FALSE);
  }
  
  _P.LastFoundStationId = -1;  
  _P.UserFlags.Raw = 0; // Per il debug, impostare Bits.Start per la partenza automatica.
  _P.StopTime = DRIVE_PARAMS__NO_STOP_TIME; // in visualizzazione me lo mette come "push to go"  
  
  APPL_DRIVE_TARGET_DUTY_Init();
  
  _low_voltage_detected = 0;  
    
  Stats.StationZero_Timer = 0;  
  
  // guardo se devo fare la calibrazione dei sensori al primo start dopo power-on
  _P.CalibStatus = (EEvar.PowerOnCalib == POWER_ON_CALIB__EVERY_TIME) ? CALIB_STATUS__TODO : CALIB_STATUS__SKIP;    
  _calib_mode = CLM__TURN;
  
  _P.CalibRequestCmd = ACTION_VALUE__NONE;

  _P.TimerStationCalibRequired = 0;
  
  if (RTC_REGISTER_Data->LowVoltageStatus > 1)
  {
    // valore non corretto di low voltage !!!
    RTC_REGISTER_Data->LowVoltageStatus = 0;
  }
  
  SYSTEM_DATA.ForceApplDriveStartWhenReady = ACTION_VALUE__NONE; // flag partenza auto
}

// ************************************************************************************************
// ************************************************************************************************
// ************************************************************************************************

typedef enum {
  RELOAD_TIMERS__FALSE = 0,
  RELOAD_TIMERS__TRUE,  
} t_ReloadTimers;

static void _set_DRS__RUN(t_ReloadTimers reload_timers)
{
  APPL_DRIVE_TARGET_DUTY_SetSlowMode(SLOW_MODE__RESTART);
  
  _DRS = DRS__RUN;
  
  _P.CalibStatus = CALIB_STATUS__SKIP; // IMPORTANTE! se non metto SKIP e se vado in run dopo ExecCalib (premo start "prima"), poi mi fa la calib al successivo tag
                                       // quando parto per il run si deve andare di default in SKIP, altrimenti prima avrei chiamato set_drs__calib!
  
  _P.StopTime = 0; // in visualizzazione me lo mette come "---"
  _P.DownloadTaskStatus = DOWNLOAD_TASK_STATUS__DISABLED; // appena riparto non serve piu' scaricare dei task, il prossimo download lo faccio al termine del giro !!!
  
  BUZZER_SetMode(BZM__SLOW_BEEP, BUZZER_TIME_INF);
  EXT_BUZZER_SetMode_OFF();
  
  LEDS_SetMode(LDC__GREEN,  LDM__ON);
  LEDS_SetMode(LDC__YELLOW, LDM__FAST_BLINK);
  
  if (reload_timers == RELOAD_TIMERS__TRUE)
  {
    _timer_ignore_tag = TIMER_IGNORE_TAG_RELOAD;  
    _P.TimerRunWithoutTag = EEvar.MaxRunTimeWithoutTag;
    _P.TimerRunAfterPreTagArea = 0xffff; // disabilitato
    _P.TimerRunAfterZExt = 0xffff; // disabilitato
  }
  
  _P.StopCond = STOP_COND__NONE;
  
}

static void _set_DRS__CALIB(void)
{
  _DRS = DRS__CALIB;        
  
  _P.CalibStatus = CALIB_STATUS__INIT;
  
  _P.StopTime = 0; // in visualizzazione me lo mette come "---"
  _P.DownloadTaskStatus = DOWNLOAD_TASK_STATUS__DISABLED; // come nella funzione precedente (vedi sopra)
    
  BUZZER_SetMode(BZM__SLOW_BEEP, BUZZER_TIME_INF);
  
  LEDS_SetMode(LDC__GREEN,  LDM__FAST_BLINK);
  LEDS_SetMode(LDC__YELLOW, LDM__FAST_BLINK);
  
  _timer = 3500;
  _timeout_calib = 20000; // dopo questo tempo -> errore
  
  _P.StopCond = STOP_COND__NONE;
  
}

static void _set_DRS__STOP(void)
{
  _DRS = DRS__STOP; // *** ripartenza manuale ***
  
  _P.BackTo0 = 0; 
  _P.StopTime = DRIVE_PARAMS__NO_STOP_TIME; // in visualizzazione me lo mette come "push to go"
  _P.CalibRequestCmd = ACTION_VALUE__NONE; // entro in stop e posso, da fuori, settare questo flag; se lo settano prima di arrivare qui lo devo resettare
  if (_P.DownloadTaskStatus == DOWNLOAD_TASK_STATUS__WAIT) _P.DownloadTaskStatus = DOWNLOAD_TASK_STATUS__ENABLED;

  BUZZER_SetMode_OFF();
  
  // EXT_BUZZER_SetMode_OFF(); --> NOTA BENE: non spengo il buzzer esterno, 
  //                                          di solito si spegne dopo un certo tempo, ma 
  //                                          ad una stazione potrei aver impostato buzzer infinito che
  //                                          lo spegne poi l'utente con il tasto piccolo!
  
  APPL_DRIVE_BUTTON_Reset(); // cancello flag in sospeso
  
  _low_voltage_detected = 0;
    
  
}

static u8 _rfid_is_my_dest(void)
{
  if ((_P.DestinationId == -1) && (_P.DestinationId2nd == -1)) return 1; // nessuna stazione di destinazione prevista
  if (_S->StationId == _P.DestinationId) return 1;
  if (_S->StationId == _P.DestinationId2nd) return 1;
  if (_S->EvalAlways) return 1;
  return 0;
}

static u8 _rfid_eval(void)
{
  s8 station_index;

  if (_timer_ignore_tag /* viene ricaricato solo quando vado in run */) return 0;

  if (!MAIN_COMM_Helper_IsRfidDetected()) return 0;
        
  // qualunque sia la stazione trovato, disabilito questo timer
  // potrei avere la PreTagArea sul percorso anche per un tag che non è previsto nella mia ricetta!
  // ad esempio perche' sto tornando indietro riutilizzando la banda di andata e il tag e' sull'altro lato
  _P.TimerRunAfterPreTagArea = 0xffff;
  _P.TimerRunAfterZExt = 0xffff;

  station_index = TAGS_SearchTagCode(MAIN_COMM_Helper_GetTagCode()); 
  if (station_index == -1) return 0; // non era una stazione nota
          
  _S = TAGS_Items(station_index);
   
  _P.LastFoundStationId = _S->StationId; // salvo l'id della stazione trovata, solo per visualizzazione
  
  if (!_rfid_is_my_dest()) return 0;

  // salvo il tag trovato (solo se rientra fra quelli validi) !!!
  RTC_REGISTER_Set_LastValidTagCode(MAIN_COMM_Helper_GetTagCode()); 

  // faccio suonare per una attimo il buzzer esterno
  EXT_BUZZER_SetMode(EBM__ON, 500);
  

  return 1;
}

void APPL_DRIVE_Task1ms(void)
{
  static u16 m1000 = 0;
  
  static u16 timer_station_roll_on = 0;
  static u16 timer_station_turn = 0;  
  static u8 hub_move = HBM__NONE;  
  
  if (_timer) _timer--;
  if (_timer_calib) _timer_calib--;
  if (_timeout_calib) _timeout_calib--;  
  if (_timer_ignore_tag) _timer_ignore_tag--;
  if (_timer_ignore_outrange) _timer_ignore_outrange--;
  if (_timer_run_in_low_voltage) _timer_run_in_low_voltage--;  
  if (timer_station_roll_on) timer_station_roll_on--;
  if (timer_station_turn) timer_station_turn--;   
  if ((_P.TimerRunAfterPreTagArea > 0) && (_P.TimerRunAfterPreTagArea != 0xffff)) _P.TimerRunAfterPreTagArea--;  
  if ((_P.TimerRunAfterZExt > 0) && (_P.TimerRunAfterZExt != 0xffff)) _P.TimerRunAfterZExt--;  
  if ((_P.StopTime > 0) && (_P.StopTime != DRIVE_PARAMS__NO_STOP_TIME)) _P.StopTime--;
  
  APPL_DRIVE_RUN_Task1ms();
  APPL_DRIVE_BUTTON_Task1ms();
  
  if (++m1000 >= 1000)
  {    
    m1000 = 0;
    // task 1s
    if (_P.TimerStationCalibRequired) _P.TimerStationCalibRequired--;
    if (_P.TimerRunWithoutTag) _P.TimerRunWithoutTag--;
    if (Stats.StationZero_Timer < 0xffff) Stats.StationZero_Timer++;
  }
  
  if (_APS == APS__MANUAL_MODE)
  {
    switch (_DRS)
    {
      default:
      case DRS__INIT:      
        APPL_DRIVE_MANUAL_Reset();
        if (!_timer) 
        {
          _DRS = DRS__RUN;          
          BUZZER_SetMode(BZM__SLOW_BEEP, BUZZER_TIME_INF);
          LEDS_SetMode(LDC__GREEN,  LDM__ON);
          LEDS_SetMode(LDC__YELLOW, LDM__FAST_BLINK);
        }
        break;
        
      case DRS__RUN:        
        BUZZER_SetMode(BZM__SLOW_BEEP, BUZZER_TIME_INF);
        if (LASER_Is_ProtectedAreaDetected())
        {
          // NB: A PIU' ALTO LIVELLO -> MOTORS_EN = 0
          // area protetta -> mi fermo (con il reset tengo a zero tutto)
          APPL_DRIVE_MANUAL_Reset();
          // aspetto un po' prima di ripartire altrimenti "Eval" mi ha già riportato il duty al target nel tempo che impiega il laser a liberare i motori
          _timer = 5000;
        }
        else if (_timer)
        {
          APPL_DRIVE_MANUAL_Reset();
        }
        else
        {
          // l'utente modifichera' da tool i parametri:
          // - ManualTargetDuty
          // - ManualTargetBalance
          // la f che segue aggiornera' i valori da applicare al motore
          APPL_DRIVE_MANUAL_Eval();
        }
        break;
    }
  }
  else if (_APS != APS__READY)
  {
    // tengo la potenza a zero !!!
    APPL_DRIVE_RUN_Reset();
  }
  else /* _APS == APS__READY */
  {
    APPL_DRIVE_TARGET_DUTY_Task1ms();
    
    if (SUPPLY_MANAGER_IsNominalVoltage())
    {
      RTC_REGISTER_Data->LowVoltageStatus = 0;
    }
    if (!_low_voltage_detected)
    {
      _timer_run_in_low_voltage = TIMER_RUN_IN_LOW_VOLTAGE_RELOAD;
    }
    
    switch (_DRS)
    {
      default:      
      case DRS__INIT: {
        _set_DRS__STOP();        
        _P.StopCond = STOP_COND__INIT;
      } break;
        
          
      case DRS__RUN: {
        APPL_DRIVE_RUN_Eval();
        BUZZER_SetMode((_P.BackTo0) ? BZM__FAST_BEEP : BZM__SLOW_BEEP, BUZZER_TIME_INF);
        
        // *** tensione sui motori molto bassa !!!
        if (SYSTEM_DATA.PowerSupplies.Motors < 12000)
        {
          // possibile che il LASER SCANNER non sia ancora pronto
          ///////////////////////////////////            APPL_DRIVE_TARGET_DUTY_SetSlowMode_ProtArea();
        }

        // *** gestione LASER
        if (LASER_Is_ProtectedAreaDetected())
        {
          // NB: A PIU' ALTO LIVELLO -> MOTORS_EN = 0
          // area protetta -> mi fermo
          APPL_DRIVE_TARGET_DUTY_SetSlowMode_ProtArea();
          // accendo il buzzer esterno, TODO: opzione in calibrazione
          EXT_BUZZER_SetMode(EBM__ON, 1000);
        }
        else if (LASER_Is_WarningAreaDetected())
        {
          // area di warning -> rallento
          APPL_DRIVE_TARGET_DUTY_SetSlowMode(SLOW_MODE__WARNING_AREA);
        }
                
        // *** gestione MAG AREA
        if (EEvar.ZExtValueTh && (SYSTEM_DATA.ZExtValue > EEvar.ZExtValueTh))
        {
          _P.TimerRunAfterZExt = (EEvar.MaxRunTimeAfterZExtX01 >= 200) ? 20000 : (u16)EEvar.MaxRunTimeAfterZExtX01 * 100;
          APPL_DRIVE_TARGET_DUTY_SetSlowMode(SLOW_MODE__ZEXT);
        }
        if (APPL_POS_IsPreTagArea())
        {
          // ho trovato l'area molto grande che mi dice che da li a poco ci sara' un tag
          // carico il timer che mi fermera' se non trovo un tag da li a poco
          _P.TimerRunAfterPreTagArea = (EEvar.MaxRunTimeAfterPreTagArea >= 60) ? 60*1000 : (u16)EEvar.MaxRunTimeAfterPreTagArea * 1000;
        }
        if (APPL_POS_IsBigArea())
        {
          // rallento e basta, poi se trovo un tag mi fermo anche !!!
          // ma finita la big area e scaduto il timeout riparto come prima
          APPL_DRIVE_TARGET_DUTY_SetSlowMode(SLOW_MODE__BIG_AREA);
        }
        if (APPL_POS_IsTwoAree())
        {
          APPL_DRIVE_TARGET_DUTY_SetSlowMode(SLOW_MODE__TWO_AREE);
        }
        if (APPL_POS_IsFarFromZero())
        {
          APPL_DRIVE_TARGET_DUTY_SetSlowMode(SLOW_MODE__FAR_FROM_ZERO);
        }

        // *** FUNZIONAMENTO NORMALE
        if (!APPL_DRIVE_TARGET_DUTY_IsSlowMode()) 
        {
          APPL_DRIVE_TARGET_DUTY_SetFastMode();          
        }

        // *** CONDIZIONI DI USCITA
        if (APPL_DRIVE_BUTTON_IsStop())
        {
          _DRS = DRS__PRE_STOP;
          _P.StopCond = STOP_COND__USERSTOP;
          BUZZER_SetMode(BZM__ON, BUZZER_TIME_INF);
        }
        else if (!_P.TimerRunWithoutTag)
        {
          _DRS = DRS__PRE_STOP; 
          _P.StopCond = STOP_COND__TIMEOUT_TAG;
          BUZZER_SetMode_ERROR();
        }
        else if (!_P.TimerRunAfterPreTagArea)
        {
          _DRS = DRS__PRE_STOP; 
          _P.StopCond = STOP_COND__PRE_TAG_AREA;
          BUZZER_SetMode_ERROR();          
        }
        else if (!_P.TimerRunAfterZExt)
        {
          _DRS = DRS__PRE_STOP; 
          _P.StopCond = STOP_COND__ZEXT;
          BUZZER_SetMode_ERROR();          
        }
        else if (!_timer_ignore_outrange && APPL_POS_IsOutRange())
        {
          _DRS = DRS__OUTRANGE; // se ritrovo la banda poi riparto !!!          
          BUZZER_SetMode_ERROR();          
        }
        else if (_rfid_eval())
        {
          _DRS = DRS__PRE_TAG;
        }
        else if (_low_voltage_detected && !_timer_run_in_low_voltage)
        {
          _DRS = DRS__PRE_STOP; 
          _P.StopCond = STOP_COND__TIMEOUT_LOW_VOLTAGE;
          BUZZER_SetMode_ERROR();          
        }
        else if (SUPPLY_MANAGER_IsVeryLowVoltage())
        {
          _DRS = DRS__PRE_STOP; 
          _P.StopCond = STOP_COND__VERY_LOW_VOLTAGE;
          BUZZER_SetMode_ERROR();          
        }
        else if (SUPPLY_MANAGER_IsLowVoltage())
        {
          _low_voltage_detected = 1;
          
          if (!RTC_REGISTER_Data->LowVoltageStatus)
          {
            if (TAGS_HasRecharge())
            {
              // continuo ad andare fino a che non trovo la stazione di ricarica
              RTC_REGISTER_Data->LowVoltageStatus = 1;
            }
            else
            {
              // mi fermo subito, inutile continuare tanto NON ho la stazione di ricarica
              _DRS = DRS__PRE_STOP; 
              _P.StopCond = STOP_COND__LOW_BATT_NO_RECHARGE;
              BUZZER_SetMode_ERROR();              
            }
          }
        }
      } break;
      

      case DRS__OUTRANGE: {
        APPL_DRIVE_TARGET_DUTY_SetZERO();
        APPL_DRIVE_RUN_Eval();
        if (SYSTEM_DATA.DriveParams.Duty)
        {
          // potrei ritrovare la banda mentre mi sto fermando, magari era solo un buco di qualche cm
          _timer = 5000;
        }
        if (!_timer)
        {
          // da quando ho il duty a 0 vado in stop definitivo dopo il tempo impostato sopra
          _set_DRS__STOP();
          _P.StopCond = STOP_COND__OUTRANGE;
        }
        else if (APPL_DRIVE_BUTTON_IsStop())
        {
          _set_DRS__STOP();
          _P.StopCond = STOP_COND__USERSTOP;          
        }
        else if (_rfid_eval())
        {
          // mentre mi stavo fermando ho trovato un tag!          
          _DRS = DRS__PRE_TAG;
        }
        else if (!APPL_POS_IsOutRange())
        {
          // se nel frattempo sono tornato in banda -> riparto in automatico
          _set_DRS__RUN(RELOAD_TIMERS__FALSE);
        }        
      } break;
        

      case DRS__CALIB: {
        switch (_P.CalibStatus)
        {
          default:
          case CALIB_STATUS__TODO: 
          {
            // da qui ci passo solo per andare in errore
            // nel caso in cui la calibrazione fallisce entro qui e poi stop            
            _DRS = DRS__PRE_STOP; 
            _P.StopCond = STOP_COND__CALIB_ERROR;
            BUZZER_SetMode_ERROR();            
          } break;
          
          case CALIB_STATUS__SKIP:
          case CALIB_STATUS__DONE:
          {
            // calibrazione completata, posso andare in run
            //
            APPL_DRIVE_BUTTON_IsStop(); // cancello flag in sospeso
            _set_DRS__RUN(RELOAD_TIMERS__TRUE);
          } break;
            
          case CALIB_STATUS__INIT:
          {
            APPL_DRIVE_RUN_Reset();
            if (SYSTEM_DATA.PowerSupplies.Motors < 12000)
            {
              // tensione sui motori molto bassa !!!
              // possibile che il LASER SCANNER non sia ancora pronto 
              // ricarico il timer e aspetto
              _timer = 2000;
            }            
            if (!_timeout_calib)
            {
              // errore: esco per timeout
              _P.CalibStatus = CALIB_STATUS__TODO;
            }
            else if (!_timer)
            {
              if (_calib_mode == CLM__TURN)
              {
                // sono pronto per girare
                _P.CalibStatus = CALIB_STATUS__TURN_OUT;
                // imposto i parametri
                if (EEvar.CalibTurnTime > 0)
                {
                  // CW
                  _timer_calib = (u16)( EEvar.CalibTurnTime) * 100;
                  SYSTEM_DATA.DriveParams.Balance = -1000;
                }
                else /* if (EEvar.CalibTurnTime < 0) */
                {
                  // CCW
                  _timer_calib = (u16)(-EEvar.CalibTurnTime) * 100;
                  SYSTEM_DATA.DriveParams.Balance =  1000;
                }                
              }
              else /* CLM__FWD */
              {
                // sono pronto per andare avanti!
                // nota: nelle prec ver andava avanti per max (u16)(EEvar.CalibFwdTime) * 100
                //       se durante questo tempo non vedeva piu' la banda allora calib
                //       altrimenti skip
                // adesso vado avanti per max 10 secondi, fino a che non vedo piu' la banda
                _P.CalibStatus = CALIB_STATUS__GO_FWD_1;
                _timer_calib = 10000;                
              }
            }              
          } break;
            
          case CALIB_STATUS__TURN_OUT:
          {
            APPL_DRIVE_TARGET_DUTY_SetValue((u16)EEvar.CalibTurnPower * 10);
            APPL_DRIVE_RUN_Eval_DutyOnly();
            if (LASER_Is_ProtectedAreaDetected()) 
            {
              // errore: esco perche' ho trovato l'area protetta
              _P.CalibStatus = CALIB_STATUS__TODO;
            }
            else if (!_timer_calib) 
            {
              _P.CalibStatus = CALIB_STATUS__TURN_OUT_END;
            }
          } break;
                    
          case CALIB_STATUS__TURN_OUT_END:
          {
            APPL_DRIVE_TARGET_DUTY_SetZERO();
            APPL_DRIVE_RUN_Eval_DutyOnly();
            if (LASER_Is_ProtectedAreaDetected()) 
            {
              // errore: esco perche' ho trovato l'area protetta
              _P.CalibStatus = CALIB_STATUS__TODO;
            }
            else if (SYSTEM_DATA.DriveParams.Duty)
            {
              // mi sto fermando, ricarico il timer
              _timer = 2000;
            }
            else if (!_timer)
            {
              _P.CalibStatus = CALIB_STATUS__WAIT_SENSOR_AFTER_TURN;
              // imposto un timeout
              _timer = 2000;
              // faccio partire la calibrazione
              if (!_P.TimerStationCalibRequired) _do_calib();
            }
          } break;
          
          case CALIB_STATUS__GO_FWD_1:
          {
            APPL_DRIVE_TARGET_DUTY_SetValue((u16)EEvar.CalibFwdPower * 10);
            APPL_DRIVE_RUN_Eval();
            if (APPL_POS_IsOutRange())
            {
              // sono fuori dalla banda, vado avanti per il tempo impostato poi calibro
              _timer_calib = (u16)(EEvar.CalibFwdTime) * 100;  
              _P.CalibStatus = CALIB_STATUS__GO_FWD_1_OUT;
              // da qui in poi non valuto piu' il balance
              SYSTEM_DATA.DriveParams.Balance = (s16)EEvar.CalibFwdBalance * 2;
            }
            else if (LASER_Is_ProtectedAreaDetected()) 
            {
              // ho trovato l'area protetta, provo a ripartire senza fare la calibrazione
              _P.CalibStatus = CALIB_STATUS__SKIP;
            }
            else if (!_timer_calib) 
            {
              // e' scaduto il tempo max che avevo per trovare la zona senza banda, provo a ripartire
              _P.CalibStatus = CALIB_STATUS__SKIP;              
            }
          } break;

          case CALIB_STATUS__GO_FWD_1_OUT:
          {
            APPL_DRIVE_TARGET_DUTY_SetValue((u16)EEvar.CalibFwdPower * 10);
            APPL_DRIVE_RUN_Eval_DutyOnly();
            if (LASER_Is_ProtectedAreaDetected()) 
            {
              // ho trovato l'area protetta, provo a ripartire senza fare la calibrazione
              _P.CalibStatus = CALIB_STATUS__SKIP;
            }
            else if (!_timer_calib) 
            {              
              // sono andato avanti per il tempo impostato --> posso calibrare
              _P.CalibStatus = CALIB_STATUS__GO_FWD_1_END;              
            }
          } break;
          
          case CALIB_STATUS__GO_FWD_1_END:
          {
            APPL_DRIVE_TARGET_DUTY_SetZERO();
            APPL_DRIVE_RUN_Eval_DutyOnly();
            if (LASER_Is_ProtectedAreaDetected())
            {
              // errore: esco perche' ho trovato l'area protetta
              _P.CalibStatus = CALIB_STATUS__SKIP;
            }
            else if (SYSTEM_DATA.DriveParams.Duty)
            {
              // mi sto fermando, ricarico il timer
              _timer = 2000;
            }
            else if (_timer)
            {
              // aspetto
            }
            else if (!APPL_POS_IsOutRange())
            {
              // errore: esco perche' sono sulla banda
              _P.CalibStatus = CALIB_STATUS__SKIP;
            }
            else
            {
              // sono ancora fuori dalla banda --> calibro
              _P.CalibStatus = CALIB_STATUS__WAIT_SENSOR_AFTER_FWD;
              // imposto un timeout
              _timer = 2000;
              // faccio partire la calibrazione
              if (!_P.TimerStationCalibRequired) _do_calib();              
            }            
          } break;
            
          case CALIB_STATUS__WAIT_SENSOR_AFTER_TURN:
          {
            APPL_DRIVE_RUN_Reset();
            if (!_timer)
            {
              // ora sono pronto per girare indietro
              _P.CalibStatus = CALIB_STATUS__TURN_BACK;
              //              
              if (EEvar.CalibTurnTime > 0)
              {
                // CCW
                _timer_calib = (u16)( EEvar.CalibTurnTime) * 100;
                SYSTEM_DATA.DriveParams.Balance =  1000;
              }
              else /* if (EEvar.CalibTurnTime < 0) */
              {
                // CW
                _timer_calib = (u16)(-EEvar.CalibTurnTime) * 100;
                SYSTEM_DATA.DriveParams.Balance = -1000;
              }
            }
          } break;
            
          case CALIB_STATUS__WAIT_SENSOR_AFTER_FWD:
          {
            APPL_DRIVE_RUN_Reset();
            if (!_timer)
            {
              _P.CalibStatus = CALIB_STATUS__GO_FWD_2;
              _timer_calib = 10000; // tempo per ritrovare la banda
              SYSTEM_DATA.DriveParams.Balance = (s16)EEvar.CalibFwdBalance * 2;
            }
          } break;
            
          case CALIB_STATUS__TURN_BACK:
          {
            APPL_DRIVE_TARGET_DUTY_SetValue((u16)EEvar.CalibTurnPower * 10);
            APPL_DRIVE_RUN_Eval_DutyOnly();
            if (LASER_Is_ProtectedAreaDetected()) 
            {
              // qualcuno si e' messo davanti mentre tornavo indietro
              // possibile anche che lo vogliano portare sulla banda a spinta
              // la calibrazione l'ho gia' fatta -> vado in run
              // se poi qualcosa non va uscira' con errore
              _P.CalibStatus = CALIB_STATUS__DONE;
            }
            else if (!_timer_calib) 
            {
              _P.CalibStatus = CALIB_STATUS__TURN_BACK_END;
            }
          } break;
                    
          case CALIB_STATUS__TURN_BACK_END:
          {
            APPL_DRIVE_TARGET_DUTY_SetZERO();
            APPL_DRIVE_RUN_Eval_DutyOnly();
            if (LASER_Is_ProtectedAreaDetected()) 
            {
              // *** COME SOPRA ***
              _P.CalibStatus = CALIB_STATUS__DONE;
            }
            else if (SYSTEM_DATA.DriveParams.Duty)
            {
              // mi sto fermando, ricarico il timer
              _timer = 2000;
            }
            else if (!_timer)
            {
              _P.CalibStatus = CALIB_STATUS__DONE;                
            }              
          } break;
          
          case CALIB_STATUS__GO_FWD_2:
          {
            APPL_DRIVE_TARGET_DUTY_SetValue((u16)EEvar.CalibFwdPower * 10);
            APPL_DRIVE_RUN_Eval_DutyOnly();
            if (!APPL_POS_IsOutRange())
            {
              // ho ritrovato la banda, provo a ripartire !!!
              _P.CalibStatus = CALIB_STATUS__DONE;
            }
            else if (LASER_Is_ProtectedAreaDetected())
            {
              // qualcuno si e' messo davanti mentre tornavo indietro
              // possibile anche che lo vogliano portare sulla banda a spinta
              // la calibrazione l'ho gia' fatta -> vado in run
              // se poi qualcosa non va uscira' con errore
              _P.CalibStatus = CALIB_STATUS__DONE;
            }
            else if (!_timer_calib) 
            {
              // e' scaduto il tempo senza aver ritrovato la banda, mi fermo
              _P.CalibStatus = CALIB_STATUS__GO_FWD_2_END;
            }
          } break;
            
          case CALIB_STATUS__GO_FWD_2_END:
          {
            APPL_DRIVE_TARGET_DUTY_SetZERO();
            APPL_DRIVE_RUN_Eval_DutyOnly();
            if (LASER_Is_ProtectedAreaDetected()) 
            {
              // *** COME SOPRA ***
              _P.CalibStatus = CALIB_STATUS__DONE;
            }
            else if (SYSTEM_DATA.DriveParams.Duty)
            { 
              // mi sto fermando, ricarico il timer
              _timer = 2000;
            }
            else if (!_timer)
            {
              _P.CalibStatus = CALIB_STATUS__DONE;                
            }              
          } break;
          
        } 
      } break;
        
        
      case DRS__PRE_TAG: {
        APPL_DRIVE_TARGET_DUTY_SetZERO();
        APPL_DRIVE_RUN_Eval();
        if (!SYSTEM_DATA.DriveParams.Duty) _DRS = DRS__TAG;
      } break;
      
      
      case DRS__TAG: {
        // ****************************************************************************************
        // NOTA BENE: dopo questo case non devo piu' dipendere da _S
        //            i dati in _S possono venire sovrascritti se esiste DownloadTask !!!
        // ****************************************************************************************
        APPL_DRIVE_RUN_Reset();
        //
        if (TAGS_IsRechargeId(_S->StationId))
        {
          Stats.StationZero_Counter++;
          Stats.StationZero_LapTime = Stats.StationZero_Timer;
          Stats.StationZero_Timer = 0;
        }
        // 
        _set_stations_drive_params(_SKIP_DOWNLOAD_TASK__FALSE);
        //
        _P.CurrentTurnTimeX05 = _S->TurnTimeX05;
        // faccio suonare il buzzer esterno (si ferma da solo passato il tempo)
        EXT_BUZZER_SetMode(_S->ExtBuzzerModeOnStop, ((u16)_S->ExtBuzzerTimeOnStopX2 * 2 >= 60) ? EXT_BUZZER_TIME_INF : (u16)_S->ExtBuzzerTimeOnStopX2 * 2 * 1000);
        // guardo se a questa stazione devo fare la calibrazione
        if (_S->ExecCalib)
        {
          _P.CalibStatus = CALIB_STATUS__TODO;
          _calib_mode = _S->CalibMode;
        }
        // !! IMPOSTO STOP TIME !!
        if (!TIME_MANAGER_IsWorkTime() || _P.BackTo0)
        {
          if (!TAGS_HasRecharge() || TAGS_IsRechargeId(_S->StationId))
          {
            // se non ho la stazione di ricarica oppure se sono arrivato alla stazione di ricarica, mi fermo
            _P.StopTime = DRIVE_PARAMS__NO_STOP_TIME; 
          }
          else
          {
            // alla fine del turno, se c'e' la stazione di ricarica -> vado avanti senza fare soste a tempo
            _P.StopTime = 0; 
          }                
        }
        else if (RTC_REGISTER_Data->LowVoltageStatus && TAGS_IsRechargeId(_S->StationId))
        {
          // sono in LOW VOLTAGE e ho trovato stazione di ricarica -> mi fermo !
          _P.StopTime = DRIVE_PARAMS__NO_STOP_TIME;
        }              
        else if ((u32)_S->StopTimeX2 * 2 >= 500)
        {
          _P.StopTime = DRIVE_PARAMS__NO_STOP_TIME;
        }
        else if (_P.DownloadTaskStatus == DOWNLOAD_TASK_STATUS__WAIT)
        {
          // se devo scaricare un task -> MI FERMO
          // al termine del download sapra' anche cosa fare
          _P.StopTime = DRIVE_PARAMS__NO_STOP_TIME; 
        }
        else
        {
          _P.StopTime = (u32)_S->StopTimeX2 * 2 * 1000;                
        }        
        // guardo se devo riavviare la mag board
        if (_P.StopTime >= 4000) 
				{
					// resetto solo se non sto tornando alla 0 !!!
					SYSTEM_DATA.TimerResetSensorBar = 1000;
				}
        // !! IMPOSTO HUB MOVE !!
        // prima, se in low voltage, alla prima stazione tiravo giu' l'attuatore
        // ora proseguo come al solito e vado a cercare la stazione di carica
        hub_move = _S->HubMove;
        // valuto ora come muovere hub_move
        switch (hub_move)
        {
          default:
          case HBM__NONE:
            // non faccio niente
            break;
          
          case HBM__DOWN:
            APPL_HUB_MoveDown();
            break;
          
          case HBM__UP:
            APPL_HUB_MoveUp();
            break;
        }
        // !! IMPOSTO ROLL ON TIME !!
        _P.CurrentRollOnTimeX02 = _S->RollOnTimeX02;
        // ****************************************************************************************
        _DRS = DRS__TAG_HUB_MOVE;
      } break;
        
      
      case DRS__TAG_HUB_MOVE: {
        APPL_DRIVE_RUN_Reset();
        {
          u8 go_next = 0;
          if (hub_move != HBM__NONE)
          {
            // !!! attenzione che se l'attuatore non e' partito allora il flag END OF TRAVEL non viene mai settato !!!
            if (APPL_HUB_HasResult())
            {
              // qui il motore e' gia' fermo
              if (APPL_HUB_IsEndOfTravel())
              {
                go_next = 1;                
              }
              else
              {
                _DRS = DRS__PRE_STOP;
                _P.StopCond = STOP_COND__ATTUATORE_ERROR;
                BUZZER_SetMode_ERROR();
              }
            }
          }
          else
          {
            go_next = 1;
          }
          if (go_next)
          {
            //
            // setto il timer a 0, se devo fare un roll on -> carico il timer
            timer_station_roll_on = 0;
            //
            if (_P.CurrentRollOnTimeX02 > 0)
            {
              /* CW */
              timer_station_roll_on = (u16)( _P.CurrentRollOnTimeX02) * 200;
              HW_Roll_ON_FWD();
            }
            else
            {
              /* CCW */
              timer_station_roll_on = (u16)(-_P.CurrentRollOnTimeX02) * 200;
              // TODO: fare in modo che i rulli vadano in senso contrario
              //HW_Roll_ON_REV();
            }
            //
            _DRS = DRS__TAG_ROLL_ON;
            // 
          }
        }
      } break;
        
        
      case DRS__TAG_ROLL_ON: {
        APPL_DRIVE_RUN_Reset();
        if (!timer_station_roll_on)
        {
          //
          HW_Roll_OFF();
          //
          _DRS = DRS__TAG_STOP_TIME;
          APPL_DRIVE_BUTTON_IsStart(); // cancello flag in sospeso
          APPL_DRIVE_BUTTON_IsStop();  // anche per lo stop !!! -> per reset della variabile che simula lo stop
        }
      } break;
      
      
      case DRS__TAG_STOP_TIME: { // mi fermo per il tempo che ho impostato nella ricetta !!!
        APPL_DRIVE_RUN_Reset();
        if (APPL_DRIVE_BUTTON_IsStart())
        {
          // se premo start allora vado subito in run -> SALTO LA ROTAZIONE
          //
          APPL_DRIVE_BUTTON_IsStop(); // cancello flag in sospeso
          _set_DRS__RUN(RELOAD_TIMERS__TRUE);          
        } 
        else if (APPL_DRIVE_BUTTON_IsStop())
        {
          // il tasto fisico che fa start e stop e' sempre lo stesso; quando l'utente preme il 
          // tasto fisico il programma entra nell'if precedente (viene interpretato come start)
          // entro qui solo se c'e' impostato lo userflag di stop !!!
          // 
          _set_DRS__STOP();
          _P.StopCond = STOP_COND__USERSTOP;
        }
        else if (!_P.CurrentTurnTimeX05)
        {
          // NESSUNA ROTAZIONE IMPOSTATA, ATTENDO SOLO CHE FINISCA LO STOPTIME IMPOSTATO
          //          
          if (!_P.StopTime)
          {
            _DRS = DRS__TAG_PAUSE_TIME;
            APPL_DRIVE_BUTTON_IsStart(); // cancello flag in sospeso
            _timer = 0; // nessuna attesa ulteriore in questo caso per essere sicuri che la scheda mag sia ripartita
          }
          else if (_P.StopTime == DRIVE_PARAMS__NO_STOP_TIME)
          {
            _set_DRS__STOP();
            _P.StopCond = STOP_COND__NO_STOP_TIME;
          }
        }
        else
        {
          // ATTENDO CHE FINISCA LO STOPTIME IMPOSTATO POI FACCIO LA ROTAZIONE
          //
          if (!_P.StopTime || (_P.StopTime == DRIVE_PARAMS__NO_STOP_TIME))
          {
            if (_P.CurrentTurnTimeX05 > 0)
            {
              // CW
              timer_station_turn = (u16)( _P.CurrentTurnTimeX05) * 500;
              SYSTEM_DATA.DriveParams.Balance = -1000;
            }
            else /* if (_P.CurrentTurnTimeX05 < 0) */
            {
              // CCW
              timer_station_turn = (u16)(-_P.CurrentTurnTimeX05) * 500;
              SYSTEM_DATA.DriveParams.Balance =  1000;
            }
            _timer = 3500;
            _DRS = DRS__TAG_TURN;
          }
        }
      } break;
      
      
      case DRS__TAG_TURN: {
        APPL_DRIVE_TARGET_DUTY_SetSlowMode(SLOW_MODE__TURN_TIME);
        APPL_DRIVE_RUN_Eval_DutyOnly();
        /* per qualche secondo giro comunque, senza valutare l'out !!
					 la scheda mag deve completare il ciclo power off/on
           questo perche' magari a causa di un buco mi vede fuori dalla banda prima di uscire davvero 
         */
        if (!_timer && APPL_POS_IsOutRange())
        {
          _DRS = DRS__TAG_TURN_OUT;
        }
        if (!timer_station_turn) 
        {
          // scaduto il tempo, mi fermo comunque
          _DRS = DRS__TAG_TURN_END;
        }
      } break;
      
        
      case DRS__TAG_TURN_OUT: {
        APPL_DRIVE_TARGET_DUTY_SetSlowMode(SLOW_MODE__TURN_TIME);
        APPL_DRIVE_RUN_Eval_DutyOnly();        
        if (!APPL_POS_IsOutRange())
        {
          // ho ritrovato la banda, mi devo fermare!
          _DRS = DRS__TAG_TURN_END;
        }          
        if (!timer_station_turn) 
        {
          // scaduto il tempo, mi fermo comunque
          _DRS = DRS__TAG_TURN_END;
        }
      } break;
        
      
      case DRS__TAG_TURN_END: {
        APPL_DRIVE_TARGET_DUTY_SetZERO();
        APPL_DRIVE_RUN_Eval_DutyOnly();
        if (!SYSTEM_DATA.DriveParams.Duty)
        {
          // qui mi sono gia' fermato
          //
          // rimetto il balance a 0 (viene cmq rimesso a zero nel "tag pause time") !
          SYSTEM_DATA.DriveParams.Balance = 0;
          //
          // aspetto un attimo prima di ripartire (il tempo impostato sotto)
          // questo per lasciargli il tempo di ritrovare la banda
          if (!_P.StopTime && !_timer)
          {            
            _DRS = DRS__TAG_PAUSE_TIME;
            APPL_DRIVE_BUTTON_IsStart(); // cancello flag in sospeso		
            _timer = 0; // non ho bisogno di altre attese perche' qui la scheda mag e' gia' ripartita (dopo il power off)
          }
          else if (_P.StopTime == DRIVE_PARAMS__NO_STOP_TIME)
          {
            _set_DRS__STOP();
            _P.StopCond = STOP_COND__NO_STOP_TIME;
          }
        }
        else
        {
          // mi sto fermando, ricarico il timer
          _timer = 3000;
        }
      } break;
      
      
      case DRS__TAG_PAUSE_TIME: { // !!! ultimo stato prima di ripartire, valuto se si deve fermare perche' gli operatori sono in PAUSA !!!
          u8 can_restart = 0;

          APPL_DRIVE_RUN_Reset();

          if (SYSTEM_DATA.TimerResetSensorBar)
          {
            // la scheda mag e' ancora spenta
            // in realta' qui dentro non ci finisco mai perche' spengo la scheda solo se il tempo di sosta e' sufficientemente lungo
            _timer = RESTART_DELAY_AFTER_SENSOR_BAR_RESET;
          }
					else if (_timer)
					{
						// aspetto che la scheda mag ricarichi i parametri
					}
          else if (!TIME_MANAGER_IsPauseTime())
          {
            // non sono in pausa, riparto subito
            can_restart = 1;
          }
          else if (_P.BackTo0)
          {
            // devo tornare alla 0, riparto subito
            can_restart = 1;
          }
          else if (APPL_DRIVE_BUTTON_IsStart())
          {
            // ... se sono in pausa e premo start -> RUN
            can_restart = 1;
          }

          if (can_restart)
          {
            APPL_DRIVE_BUTTON_IsStop(); // cancello flag in sospeso

            if (_P.CalibStatus == CALIB_STATUS__TODO)
            {
              if (!LASER_Is_ProtectedAreaDetected())
              {
                _set_DRS__CALIB();
              }
              else
              {
                // segnalo all'utente che c'e' qualcosa che non va (area prot)
                // aspetto a partire con la calibrazione altrimenti andrebbe subito in ERRORE !!!
                LEDS_SetMode(LDC__GREEN,  LDM__FAST_BLINK);
                LEDS_SetMode(LDC__YELLOW, LDM__ON);
              }
            }
            else // riparto come al solito !!!
            {              
              _set_DRS__RUN(RELOAD_TIMERS__TRUE);

              // potrei essermi fermato in una zona dove il segnale e' debole, riparto comunque ma ignoro l'outrange !
              _timer_ignore_outrange = 2000;
            }            
          }
      } break;      
      
      
      case DRS__PRE_STOP: {
        APPL_DRIVE_TARGET_DUTY_SetZERO();
        APPL_DRIVE_RUN_Eval();
        if (!SYSTEM_DATA.DriveParams.Duty) _set_DRS__STOP();
      } break;
            

      case DRS__STOP: {
        APPL_DRIVE_RUN_Reset();
        if (!_timer)
        {
          //                              LED GREEN     LED YELLOW    BUZZER 
          // calib da pulsante:           ON            ON            OFF
          // calib in corso:              FAST          FAST          ON
          // calib bloccata (area prot):  FAST          ON            [vedi DRS__TAG_PAUSE_TIME]
          // pronto per partire:          3 FAST        OFF           OFF
          // batteria bassa:              OFF           3 FAST        ON
          // fuori banda:                 OFF           FAST          OFF
          // area protetta:               FAST          ON            OFF          
          // running:                     ON            FAST          ON
                    
          APPL_DRIVE_EvalExtButtons();
                              
          if ((_P.CalibRequestCmd == ACTION_VALUE__GO) || APPL_DRIVE_BUTTON_IsCalibButton())
          {
            // *** calibrazione manuale: da pulsante o da flag impostato da tool pc

            LEDS_SetMode(LDC__GREEN,  LDM__ON);
            LEDS_SetMode(LDC__YELLOW, LDM__ON);
            BUZZER_SetMode_OFF();

            _P.CalibRequestCmd = ACTION_VALUE__NONE;

            // faccio partire la calibrazione
            _do_calib();

            // aspetto 2 sec poi rimetto a 0 la var sopra, anche se va a 0 in auto alla ric della risposta
            _timer = 2000;
          }
          else if (SUPPLY_MANAGER_IsVeryLowVoltage())
          {
            // *** batteria troppo bassa, non posso fare niente !!!
            
            LEDS_SetMode(LDC__GREEN,  LDM__OFF);
            LEDS_SetMode(LDC__YELLOW, LDM__3_FAST);
            BUZZER_SetMode_ON();
          }
          else if (LASER_Is_ProtectedAreaDetected())
          {        
             // *** segnalo all'utente che c'e' qualcosa che non va (area prot)

            LEDS_SetMode(LDC__GREEN,  LDM__FAST_BLINK);
            LEDS_SetMode(LDC__YELLOW, LDM__ON);
            BUZZER_SetMode_OFF();
            
            // situazione di pericolo?
            // se il pericolo viene meno allora posso partire, qui il laser determina la situazione
            // anche perche' arrivo in questo stato dopo lo standby e il laser di solito non e' ancora pronto
            // QUINDI NON CANCELLO IL FLAG "SYSTEM_DATA.ForceApplDriveStartWhenReady" COME NEGLI ALTRI CASI
          }
          else if (SYSTEM_DATA.StandbyModeActivated)
          {
            // non faccio niente in questo caso
            // buzzer e LED sono gestiti da fuori ( TODO: controllare !!! )
            // quando questa e' vera viene prima verificata la cond che il LASER vede l'area protetta (perche' spento), in realta' non serve
          }
          else if ((_P.CalibStatus != CALIB_STATUS__TODO) && APPL_POS_IsOutRange())
          {
            // *** segnalo all'utente che c'e' qualcosa che non va (outrange)
            //     se ci fosse la calibrazione da fare allora posso partire comunque visto che, proprio perche' 
            //     non ho ancora fatto la calib, devo fare la calib per vedere la banda e poi partire

            LEDS_SetMode(LDC__GREEN,  LDM__OFF);
            LEDS_SetMode(LDC__YELLOW, LDM__FAST_BLINK);
            BUZZER_SetMode_OFF();
            
            // sono fuori dalla banda, meglio non muoversi
            // quando l'operatore lo rimettera' in banda lo fara' anche partire
            SYSTEM_DATA.ForceApplDriveStartWhenReady = ACTION_VALUE__NONE;
          }
          else
          {    
            // *** se devo fare la calibrazione oppure se non sono fuori dalla banda -> posso partire!

            // nota: al primo run faccio sempre la calibrazione
            //       solo se c'e' settato il flag dedicato !!!
                    
            if (RTC_REGISTER_Data->LowVoltageStatus)
            {
              LEDS_SetMode(LDC__GREEN,  LDM__OFF);
              LEDS_SetMode(LDC__YELLOW, LDM__3_FAST);
              BUZZER_SetMode(BZM__FAST_BEEP, BUZZER_TIME_INF);
            }
            else
            {
              LEDS_SetMode(LDC__GREEN,  LDM__3_FAST);
              LEDS_SetMode(LDC__YELLOW, LDM__OFF);
              BUZZER_SetMode_OFF();
            }
            
            if (APPL_DRIVE_BUTTON_IsStart() || (SYSTEM_DATA.ForceApplDriveStartWhenReady == ACTION_VALUE__GO))
            {
              SYSTEM_DATA.ForceApplDriveStartWhenReady = ACTION_VALUE__NONE;
              
              APPL_DRIVE_BUTTON_IsStop(); // cancello flag in sospeso

              if (_P.CalibStatus == CALIB_STATUS__TODO)
              {
                _set_DRS__CALIB(); 
              }
              else 
              {
                _set_DRS__RUN(RELOAD_TIMERS__TRUE);
              }                
            }
            else if (APPL_DRIVE_BUTTON_IsBackTo0() && TAGS_HasRecharge())
            {
              _P.BackTo0 = 1;

              APPL_DRIVE_BUTTON_IsStop(); // cancello flag in sospeso

              _set_DRS__RUN(RELOAD_TIMERS__TRUE);
            }              
          }          
        }
      } break;
      
    }
  }  
}
 
u8 APPL_DRIVE_IsStop(void)
{
  return (_DRS == DRS__STOP);  
}

void APPL_DRIVE_ForceCurrentStationId(s8 station_id)
{
  s8 index = TAGS_SearchId(station_id);
  if (index >= 0)
  {
    _S = TAGS_Items(index);
    _set_stations_drive_params(_SKIP_DOWNLOAD_TASK__TRUE); /* ho forzato da remote una stazione, non mi serve fare il download */
        
    RTC_REGISTER_Set_LastValidTagCode((u8*)&_S->TagCodes[0]); 
  }
}

u8 APPL_DRIVE_EvalExtButtons(void)
{
  if (!_P.RemoteInputEnabled) return 0;
          
  if (APPL_DRIVE_BUTTON_IsExtB1() && EEvar.ExtButtons.b1.en)
  {
    if (EEvar.ExtButtons.b1.dest >= 0) APPL_DRIVE_ForceCurrentStationId(EEvar.ExtButtons.b1.dest);    
    SYSTEM_DATA.ForceApplDriveStartWhenReady = ACTION_VALUE__GO;
    return 1;
  }

  if (APPL_DRIVE_BUTTON_IsExtB2() && EEvar.ExtButtons.b2.en)
  {
    if (EEvar.ExtButtons.b2.dest >= 0) APPL_DRIVE_ForceCurrentStationId(EEvar.ExtButtons.b2.dest);    
    SYSTEM_DATA.ForceApplDriveStartWhenReady = ACTION_VALUE__GO;
    return 1;
  }

  return 0;
}
