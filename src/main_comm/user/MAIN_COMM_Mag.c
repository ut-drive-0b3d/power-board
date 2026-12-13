#include "MAIN_COMM_Mag.h"
#include "EEvar.h"
#include "MAIN_COMM_Var.h"
#include "MAIN_COMM_VarLegacy.h"
#include "SYSTEM_DATA.h"
#include "utils.h"

#define CMD_STATUS_LEGACY               0x10
#define CMD_STATUS											0x11
#define CMD_INFO                        0x12
#define CMD_GET_VARS_MAG_ZEROS          0x30
#define CMD_MAGS_LEGACY                 0x40
#define CMD_UPDATE_OFFSET               0x41
#define CMD_SAVE_PARAMS									0x50 // da inviare per salvare in eeprom (di default solo update offset ha anche il salvataggio)
#define CMD_SET_MAG_PARAMS_LEGACY				0x51 // k filtri e numero di sensori da saltare all'inizio e alla fine
#define CMD_SET_USER_CORR_LEGACY        0x52 
#define CMD_GET_PARAMS_SYS              0x55
#define CMD_SET_PARAMS_SYS              0x56
#define CMD_GET_PARAMS_POSX             0x57
#define CMD_SET_PARAMS_POSX             0x58
#define CMD_GET_PARAMS_MAG_USER         0x59
#define CMD_SET_PARAMS_MAG_USER         0x5A

// ***

static u16 _timer_user = 0;
static u8 _retry = 0;

static void _mag_cmd_reset(void)
{
  SYSTEM_DATA.MagBoardCmd.SaveParams   = 0;
  SYSTEM_DATA.MagBoardCmd.GetParams    = 0;
  SYSTEM_DATA.MagBoardCmd.SetParams    = 0;
  SYSTEM_DATA.MagBoardCmd.UpdateOffset = 0;
  
  SYSTEM_DATA.MagBoardCmd.WriteSettingsLegacy = 0;
  SYSTEM_DATA.MagBoardCmd.WriteUserCorrectionLegacy = 0;
}

static void _set_state(t_MagBoardState state, u8 retry)
{
  SYSTEM_DATA.MagBoardState = state;
  _retry = retry;
}

static void _mag_cmd_eval(void)
{
  if (SYSTEM_DATA.MagBoardCmd.SaveParams)
  {
    SYSTEM_DATA.MagBoardCmd.SaveParams = 0;
    _set_state(MAG_BOARD_STATE__SaveParams, 0);      
  }
  else if (SYSTEM_DATA.MagBoardCmd.GetParams)
  {
    SYSTEM_DATA.MagBoardCmd.GetParams = 0;
    _set_state(MAG_BOARD_STATE__SendCmdGetParamsSys, 15);
  }
  else if (SYSTEM_DATA.MagBoardCmd.SetParams)
  {
    SYSTEM_DATA.MagBoardCmd.SetParams = 0;
    _set_state(MAG_BOARD_STATE__SendCmdSetParamsSys, 15);
  }
  else if (SYSTEM_DATA.MagBoardCmd.UpdateOffset)
  {
    SYSTEM_DATA.MagBoardCmd.UpdateOffset = 0;
    _set_state(MAG_BOARD_STATE__UpdateOffset, 0);
  }
  else if (SYSTEM_DATA.MagBoardCmd.WriteSettingsLegacy)
  {
    SYSTEM_DATA.MagBoardCmd.WriteSettingsLegacy = 0;
    _set_state(MAG_BOARD_STATE__WriteSettingsLegacy, 0);      
  }
  else if (SYSTEM_DATA.MagBoardCmd.WriteUserCorrectionLegacy)
  {
    SYSTEM_DATA.MagBoardCmd.WriteUserCorrectionLegacy = 0;
    _set_state(MAG_BOARD_STATE__WriteUserCorrectionLegacy, 0);
  }  
}

// ***

void MAIN_COMM_MAG_TaskPowerOff(void)
{
  // la board non e' alimentata
    SYSTEM_DATA.MagBoardFlags.PowerOff = 1;
}  
void MAIN_COMM_MAG_Restart_cb(void)
{
  // la board prima era spenta -> arrivo qui appena viene accesa
  SYSTEM_DATA.MagBoardFlags.PowerOff = 0;
  _set_state(MAG_BOARD_STATE__SendCmdInfo, 15);
}  

void MAIN_COMM_MAG_Init(void)
{
  _timer_user = 0;
  
  SYSTEM_DATA.MagBoardFlags.ReadZeros          = 0;
  SYSTEM_DATA.MagBoardFlags.PowerOff           = 1;
  SYSTEM_DATA.MagBoardFlags.LegacyMode         = 1;
  SYSTEM_DATA.MagBoardFlags.CommTimeout        = 0;
  SYSTEM_DATA.MagBoardFlags.GetParamsCompleted = 0;
  SYSTEM_DATA.MagBoardFlags.SetParamsCompleted = 0;
  
  _mag_cmd_reset();
  
  _set_state(MAG_BOARD_STATE__ReadStatus, 0);  
}

void MAIN_COMM_MAG_Task1ms(void)
{
  if (_timer_user) 
  {
    _timer_user--;
  }
  else
  {
    SYSTEM_DATA.MagBoardFlags.GetParamsCompleted = 0;
    SYSTEM_DATA.MagBoardFlags.SetParamsCompleted = 0;
  }
}

u8 MAIN_COMM_MAG_TxReady(void)
{
  return 1;
}
u16 MAIN_COMM_MAG_TransmitMessage(u8 *b)
{
  *(u16*)(&b[0]) = 0; // payload, di default 0
  b[2] = 0x01; // dest addr

  // ***
  
  switch (SYSTEM_DATA.MagBoardState)
  {
    default:
      _mag_cmd_reset(); // altrimenti cancello tutti i flag
      break;
    
    case MAG_BOARD_STATE__ReadStatus:
      _mag_cmd_eval(); // solo in questa condizione posso valutare eventuali input dell'utente
      break;
  }
  switch (SYSTEM_DATA.MagBoardState)
  {
    case MAG_BOARD_STATE__SendCmdInfo:
      b[3] = CMD_INFO;
      return 100;

    case MAG_BOARD_STATE__SendCmdGetParamsSys:
      b[3] = CMD_GET_PARAMS_SYS;
      return 100;
    
    case MAG_BOARD_STATE__SendCmdSetParamsSys: /* SET  SYS */
      *(u16*)(&b[0]) = sizeof(t_MAIN_COMM_SYS_EE);
      b[3] = CMD_SET_PARAMS_SYS;
      copy_struct(&b[4], (u8*)&MAIN_COMM_Var.ee.sys, sizeof(t_MAIN_COMM_SYS_EE));      
      return 100;
          
    case MAG_BOARD_STATE__SendCmdGetParamsPosx:
      b[3] = CMD_GET_PARAMS_POSX;
      return 100;
          
    case MAG_BOARD_STATE__SendCmdSetParamsPosx: /* SET  POSX */
      *(u16*)(&b[0]) = sizeof(t_MAIN_COMM_POSX_EE);
      b[3] = CMD_SET_PARAMS_POSX;
      copy_struct(&b[4], (u8*)&MAIN_COMM_Var.ee.posx, sizeof(t_MAIN_COMM_POSX_EE));      
      return 100;
          
    case MAG_BOARD_STATE__SendCmdGetParamsMagUser:
      b[3] = CMD_GET_PARAMS_MAG_USER;
      return 100;
    
    case MAG_BOARD_STATE__SendCmdSetParamsMagUser: /* SET  MAG_USER */
      *(u16*)(&b[0]) = sizeof(t_MAIN_COMM_MAG_EE_User);
      b[3] = CMD_SET_PARAMS_MAG_USER;
      copy_struct(&b[4], (u8*)&MAIN_COMM_Var.ee.mag_user, sizeof(t_MAIN_COMM_MAG_EE_User));      
      return 100;
          
    case MAG_BOARD_STATE__UpdateOffset:          
      b[3] = CMD_UPDATE_OFFSET;
      return 250;
          
    case MAG_BOARD_STATE__SaveParams:
      b[3] = CMD_SAVE_PARAMS;
      return 250;
      
    case MAG_BOARD_STATE__WriteSettingsLegacy:
      *(u16*)(&b[0]) = 4;
      b[3] = CMD_SET_MAG_PARAMS_LEGACY;
      b[4] = MAIN_COMM_VarLegacy.settings.kFilterCenter;
      b[5] = MAIN_COMM_VarLegacy.settings.kFilterExternal;
      b[6] = MAIN_COMM_VarLegacy.settings.MagToSkipFromBegin;
      b[7] = MAIN_COMM_VarLegacy.settings.MagToSkipFromEnd;
      return 250;
          
    case MAG_BOARD_STATE__WriteUserCorrectionLegacy:
      *(u16*)(&b[0]) = MAG_ZEROS_NUM * 2;
      b[3] = CMD_SET_USER_CORR_LEGACY;
      copy_struct(&b[4], (u8*)MAIN_COMM_VarLegacy.settings.UserCorrection, MAG_ZEROS_NUM * 2);
      return 250;
          
    case MAG_BOARD_STATE__ReadStatus:
    default: 
      if (SYSTEM_DATA.MagBoardFlags.ReadZeros)
      {
        b[3] = CMD_MAGS_LEGACY;
        return 20;
        
        //non ancora implementato il comando CMD_GET_VARS_MAG_ZEROS
        //b[3] = (!SYSTEM_DATA.MagBoardFlags.LegacyMode) ? CMD_GET_VARS_MAG_ZEROS : CMD_MAGS_LEGACY;
      }
      else /* read status */
      {          
        b[3] = (!SYSTEM_DATA.MagBoardFlags.LegacyMode) ? CMD_STATUS : CMD_STATUS_LEGACY;
        return 20;
      }            
      break;
  }
  // default timeout !!!
  return 100;
}
__IO u32 main_comm_mag_status_received_cnt = 0;
void MAIN_COMM_MAG_MessageReceived(u8 cmd, u8 *payload, u16 len)
{
  SYSTEM_DATA.MagBoardFlags.CommTimeout = 0;

  switch (cmd)
  {
    case CMD_STATUS_LEGACY:
      copy_struct((u8*)&MAIN_COMM_VarLegacy.status, payload, sizeof(t_MAIN_COMM_StatusLegacy));
      // salvo l'ultimo tag ricevuto (legacy mode)
      SYSTEM_DATA_Set_LastReceivedTagCode((u8*)MAIN_COMM_VarLegacy.status.TagCode);
      break;
          
    // ******************************************************
          
    case CMD_STATUS:
      copy_struct((u8*)&MAIN_COMM_Var.status, payload, sizeof(t_MAIN_COMM_Status));
      // salvo l'ultimo tag ricevuto
      SYSTEM_DATA_Set_LastReceivedTagCode((u8*)MAIN_COMM_Var.status.tag.code);
      SYSTEM_DATA_Set_MainCommStatusFlags(MAIN_COMM_Var.status.flags);
      main_comm_mag_status_received_cnt++;
      break;      
    
    // ******************************************************
          
    case CMD_INFO:        
      copy_struct((u8*)&MAIN_COMM_Var.info, payload, sizeof(t_MAIN_COMM_Info));            
      // !!!
      SYSTEM_DATA.MagBoardFlags.LegacyMode = 0;
      // vado a leggere i params sys
      _set_state(MAG_BOARD_STATE__SendCmdGetParamsSys, 15);
      return;
    
    case CMD_GET_PARAMS_SYS:
      copy_struct((u8*)&MAIN_COMM_Var.ee.sys, payload, sizeof(t_MAIN_COMM_SYS_EE));
      // vado a leggere i params posx
      _set_state(MAG_BOARD_STATE__SendCmdGetParamsPosx, 15);
      return;
    
    case CMD_GET_PARAMS_POSX:
      copy_struct((u8*)&MAIN_COMM_Var.ee.posx, payload, sizeof(t_MAIN_COMM_POSX_EE));
      // vado a leggere i params mag user
      _set_state(MAG_BOARD_STATE__SendCmdGetParamsMagUser, 15);
      return;
    
    case CMD_GET_PARAMS_MAG_USER:
      copy_struct((u8*)&MAIN_COMM_Var.ee.mag_user, payload, sizeof(t_MAIN_COMM_MAG_EE_User));
      // lettura dei params completata
      SYSTEM_DATA.MagBoardFlags.GetParamsCompleted = 1;
      _timer_user = 1000;
      // risposta ricevuta ok -> next ReadStatus
      break;
          
    // ******************************************************
          
    case CMD_SET_PARAMS_SYS:
      _set_state(MAG_BOARD_STATE__SendCmdSetParamsPosx, 15);
      return;
    
    case CMD_SET_PARAMS_POSX:
      _set_state(MAG_BOARD_STATE__SendCmdSetParamsMagUser, 15);
      return;
    
    case CMD_SET_PARAMS_MAG_USER:
      // scrittura dei params completata
      SYSTEM_DATA.MagBoardFlags.SetParamsCompleted = 1;
      _timer_user = 1000;
      // risposta ricevuta ok -> next ReadStatus
      break;
          
    // ******************************************************
          
    case CMD_MAGS_LEGACY:
      copy_struct((u8*)&MAIN_COMM_VarLegacy.mag, payload, sizeof(t_MAIN_COMM_MagLegacy));
      break;
    
    // ******************************************************
          
    case CMD_UPDATE_OFFSET:
      // risposta ricevuta ok -> next ReadStatus
      break;
      
    case CMD_SAVE_PARAMS:
      // risposta ricevuta ok -> next ReadStatus
      break;
    
    case CMD_SET_MAG_PARAMS_LEGACY:
      // risposta ricevuta ok -> next ReadStatus
      break;
    
    case CMD_SET_USER_CORR_LEGACY:
      // risposta ricevuta ok -> next ReadStatus
      break;
  }
  
  _set_state(MAG_BOARD_STATE__ReadStatus, 0);
}
void MAIN_COMM_MAG_Timeout(u8 cmd)
{
  SYSTEM_DATA.MagBoardFlags.CommTimeout = 1;
      
  if (_retry) 
    _retry--;
  
  switch (SYSTEM_DATA.MagBoardState)
  {
    default:
      if (!_retry)
        _set_state(MAG_BOARD_STATE__ReadStatus, 0);
      break;
    
    case MAG_BOARD_STATE__ReadStatus:
      if (SYSTEM_DATA.MagBoardFlags.ReadZeros)
      {
        MAIN_COMM_VarLegacy_ResetMag();
      }
      else if (SYSTEM_DATA.MagBoardFlags.LegacyMode)
      {
        MAIN_COMM_VarLegacy_ResetStatus();
      }
      else
      {
        MAIN_COMM_Var_ResetStatus();
      }
      break;
  }
}
