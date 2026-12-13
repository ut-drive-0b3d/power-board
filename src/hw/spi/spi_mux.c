#include "spi_mux.h"
#include "spi_mux_reg.h"
#include "spi_mux_low.h"

// ************************************************************

__IO t_SpiMuxStatus SpiMuxStatus;
__IO t_SpiMuxAnalog SpiMuxAnalog;

// ************************************************************
// *** MUX IN MANAGEMENT **************************************
// ************************************************************

#define DEFAULT_DEBOUNCE_TIME 100// in ms

typedef struct {
  u8      	*value;
	u8        debounce_time;
  t_LEVEL 	default_level;
  t_ENABLE	button_manager;
} t_MuxInConfig;

/**************************************************************************************************

default_level: e' lo stato di default dell'ingresso digitale.                             
  Se c'e' collegato un pulsante normalmente aperto che chiude a GND allora il default e' HIGH e
  il debounce counter inizia a contare se il circuito si chiude (se l'ingresso diventa LOW).
  Un bumper e' normalmente chiuso, quindi il default e' LOW e
  il debounce counter inizia a contare se il circuito si apre (se l'ingresso diventa HIGH)

button_manager: mi dice se la macchina a stati "stato pulsanti" e' abilitata.
  Questa macchina a stati in genere va abilitata con i pulsanti e serve per determinare se
  - il pulsante e' stato premuto (premuto per almeno 100ms e poi rilasciato);
  - il pulsante e' stato premuto a lungo (premuto per almeno 2 secondi).
  Funziona solo per default_level = HIGH.
  
**************************************************************************************************/

static const t_MuxInConfig MuxInConfig[_MUX_IN_COUNT_] = {
	{ (u8*)&SpiMuxStatus.SWITCH1, DEFAULT_DEBOUNCE_TIME, LEVEL_LOW, ON },             
	{ (u8*)&SpiMuxStatus.SWITCH2, DEFAULT_DEBOUNCE_TIME, LEVEL_LOW, ON },              
	{ (u8*)&SpiMuxStatus.SWITCH3, DEFAULT_DEBOUNCE_TIME, LEVEL_LOW, ON },         
	{ (u8*)&SpiMuxStatus.SWITCH4, DEFAULT_DEBOUNCE_TIME, LEVEL_LOW, ON },
};

__IO t_MuxIn MuxIn;
#define _S MuxIn.Status
#define _T ((u8*)(&MuxIn.Triggers))

// mi dice se � stato premuto il pulsante
static u8 L(u8 i)
{
	if (MuxInConfig[i].default_level == LEVEL_HIGH)
		return ((u8)(*(MuxInConfig[i].value)) == 0);
	else
		return ((u8)(*(MuxInConfig[i].value)) == 1);
}

static u8 H(u8 i)
{
	if (MuxInConfig[i].default_level == LEVEL_HIGH)
		return ((u8)(*(MuxInConfig[i].value)) == 1);
	else
		return ((u8)(*(MuxInConfig[i].value)) == 0);
}

static void _mux_in_Init(void)
{
	u8 i;
  for (i = 0; i < _MUX_IN_COUNT_; i++)
  {
    _S[i].counter         = 0;
    _S[i].triggered       = 0;
    _S[i].current_state   = 0;
    _S[i].pressed         = 0;
    _S[i].long_pressed    = 0;
    _S[i].timer           = 0;
    _S[i].timer_reset     = 0;    
  }
}

static void _mux_in_debouncer(void)
{
	u8 i;	
  // gestione debounce
  for (i = 0; i < _MUX_IN_COUNT_; i++)
  {
    	if (L(i)) /* pulsante premuto? */
			{
				if (_S[i].counter < 0xFF)
					_S[i].counter++;
			}
			else
			{
				_S[i].counter = 0;
			}
			
			_S[i].triggered = (_S[i].counter >= MuxInConfig[i].debounce_time) ? 1 : 0;
			
			// copio le info sopra anche in questa struttura + semplice
			_T[i] = (_S[i].triggered) ? TRIGGERED : NOT_TRIGGERED;		
  }
}

static void _mux_in_eval_states(void)
{
  u8 i;
  // macchina a stati "stato pulsanti"
  for (i = 0; i < _MUX_IN_COUNT_; i++)
  {
    if (_S[i].timer) _S[i].timer--;

    if (MuxInConfig[i].button_manager == ON)
    {
      if (_S[i].timer_reset) 
      {
				_S[i].timer_reset--;
      }
      else 
      {
				_S[i].pressed = 0;
				_S[i].long_pressed = 0;    
      }

      switch (_S[i].current_state)
      {
        default:
        case 0:
          if (H(i))
          {
            // il pulsante e' stato rilasciato, vado ad attendere che venga premuto
            _S[i].current_state = 1;        
          }
          break;

        case 1:
          if (L(i))
          {
            // il pulsante e' stato premuto -> ora aspetto 100ms prima di dire che c'e' stata una vera pressione
            _S[i].press_time = 0;
            _S[i].timer = 100;
            _S[i].current_state = 2;
          }
          break;

        case 2:
          if (H(i))
          {
            // mi rimetto in attesa che si chiuda
            // disturbo o pressione troppo veloce
            _S[i].current_state = 1;
          }
          else if (!_S[i].timer)
          {
            // pressione vera
            // guardo cosa succede dopo
            _S[i].timer = 1900;
            _S[i].current_state = 3;
          }
          else
          {
            _S[i].press_time++;            
          }          
          break;

        case 3:
          if (H(i))
          {
            // rilasciato entro il tempo max impostato sopra -> e' una pressione semplice
            // ho 500ms max per leggere "pressed" prima che venga resettato
            _S[i].pressed = 1;
            _S[i].timer_reset = 500;
            _S[i].current_state = 1;
          }
          else if (!_S[i].timer)
          {
            // -> e' stato tenuto premuto MOLTO            
            _S[i].long_pressed = 1;
            _S[i].timer_reset = 500;
            _S[i].current_state = 4;
          }
          else
          {
            _S[i].press_time++;            
          }          
          break;

        case 4:
          if (H(i))
          {
            // rilasciato 
            // ho 500ms max per leggere "long_pressed" prima che venga resettato
            _S[i].current_state = 1;
          }
          else
          {
            if (_S[i].press_time < 0xffff) _S[i].press_time++;
            _S[i].long_pressed = 1;
            _S[i].timer_reset = 500;
          }
          break;
      }      
    }
  }
}

static void _mux_in_Task1ms(void)
{
  _mux_in_debouncer();  
	_mux_in_eval_states();  
}

// ************************************************************************************************

u8 MUX_IN_IsTriggered(t_MuxInType i)
{
  return _S[i].triggered;
}

u8 MUX_IN_IsPressed(t_MuxInType i)
{
  if (_S[i].pressed)
  {
    _S[i].pressed = 0;
    _S[i].timer_reset = 0;
    return 1;
  }
  return 0;
}

u8 MUX_IN_IsLongPressed(t_MuxInType i, u16 press_time_th)
{
  if (!_S[i].long_pressed) return 0;
  if (_S[i].press_time < press_time_th) return 0;

  // se il pulsante e' ancora premuto -> mi metto in questo stato che attende che venga rilasciato !!!
  _S[i].current_state = 0;

  _S[i].long_pressed = 0;
  _S[i].timer_reset = 0;
  return 1;
}

// ************************************************************
// *** MUX IN MANAGEMENT **************************************
// ************************************************************

/*
 pull-up per tutti gli SP
 tranne per SP0 e SP7 che sono vicini ai pin che vanno al micro !!! NO !!! ora per tutti !!!
SP0		IN24_1
SP1		IN24_2
SP2		IN24_3
SP3		IN24_4
SP4		SWITCH4
SP5		SWITCH3
SP6		SWITCH2
SP7		SWITCH1

 pull-up solo per quelli free
 tutti gli altri hi-z (no pull)
SG0		free
SG1		ADC_TEMP
SG2		POWER_CART (devo leggere 3.3V o 0V)
SG3		IN_HALL (devo leggere 3.3V o 0V) ---> provo senza pull-up su scheda per leggerlo come digitale !!!
SG4		IO_SWITCH_STATUS 
SG5		ADC_24V_MAIN
SG6		free
SG7		free
SG8		POWER_LASER_STATUS (feedback da high-side)
SG9		ADC_24V_LASER
SG10	ADC_LASER_OSSD1
SG11	ADC_24V_MOTORS
SG12	ADC_LASER_EDM
SG13	ADC_LASER_OSSD2
*/

#define MUX_AN_NUM   9
u8 _mux_an_seq[MUX_AN_NUM] = {
  AN_SG1,
  AN_SG4,
  AN_SG5,
  AN_SG8,
  AN_SG9,
  AN_SG10,
  AN_SG11,
  AN_SG12,
  AN_SG13
};

typedef struct {
  s32 curr;
  s32 reg;
  s32 result;
} SpiMuxAnFlt_t;
__IO SpiMuxAnFlt_t mux_an_flts[MUX_AN_NUM];
__IO u8 mux_an_k[MUX_AN_NUM];

static void do_flt(__IO SpiMuxAnFlt_t *f, u8 k, s32 curr)
{
  f->curr = curr;
  f->reg = f->reg - (f->reg >> k) + f->curr;
  f->result = f->reg >> k;
}

void LIS302DL_Config(void)
{
  u8 status[3];
  
	LIS302DL_Write(CMD_STATUS, 0, 0, status);
	LIS302DL_Write(CMD_STATUS, 0, 0, status);
	LIS302DL_Write(CMD_STATUS, 0, 0, status);
	LIS302DL_Write(CMD_STATUS, 0, 0, status);
	LIS302DL_Write(CMD_STATUS, 0, 0, status);
	
  // https://www.nxp.com/docs/en/data-sheet/MC33975.pdf

	LIS302DL_Write(CMD_SETTINGS,    0x00, 0x0F, status); // sp as switch to ground (tranne SP0, SP1, SP2, SP3)
	LIS302DL_Write(CMD_WAKEUP_P,    0x00, 0x00, status);
	LIS302DL_Write(CMD_WAKEUP_G,    0x00, 0x00, status);
	LIS302DL_Write(CMD_METALLIC_P,  0x00, 0x00, status); // 4mA
	LIS302DL_Write(CMD_METALLIC_G,  0x00, 0x00, status);
	LIS302DL_Write(CMD_WETTIMER_P,  0x00, 0x00, status); // disabilitato
	LIS302DL_Write(CMD_WETTIMER_G,  0x00, 0x00, status);
	LIS302DL_Write(CMD_TRISTATE_P,  0x00, 0x00, status); // TODO: controllare (messo a 0 anche sp1)
	LIS302DL_Write(CMD_TRISTATE_G,  0x3F, 0x32, status); // sg13..sg8, sg5, sg4, sg1
}

static u16 _timer_an = 0;
static u8 _i_mux_an = 0;

__IO u8 SpiMuxTimerReload;

void SPI_MUX_Init(void)
{  
  u8 i = 0;
  mux_an_k[i++] = 4; // ADC_TEMP
  mux_an_k[i++] = 1; // IO_SWITCH_STATUS
  mux_an_k[i++] = 3; // ADC_24V_MAIN
  mux_an_k[i++] = 1; // POWER_LASER_STATUS
  mux_an_k[i++] = 3; // ADC_24V_LASER
  mux_an_k[i++] = 3; // ADC_LASER_OSSD1
  mux_an_k[i++] = 3; // ADC_24V_MOTORS
  mux_an_k[i++] = 3; // ADC_LASER_EDM
  mux_an_k[i++] = 3; // ADC_LASER_OSSD2

  // inizializzo il mux
  LIS302DL_LowLevel_Init();
  LIS302DL_Config();

  // setto il primo analogico
  _i_mux_an = 0;
  LIS302DL_Write2(CMD_ANALOG, 0x00, _mux_an_seq[_i_mux_an]); // set an channel	

	_timer_an = 500;
	
  // con 10 variabili da leggere, ho un refresh completo ogni 500ms
  SpiMuxTimerReload = 10;
	
	_mux_in_Init();
}

// valorizza il contenuto di SpiMuxStatus
static void _process_status(u8 *status)
{
  u8 *p, i;
    
  p = (u8*)&SpiMuxStatus.thermal_flag;
  for (i = 0; i < 8; i++)
    p[7-i] = ((status[0] & (1 << i)) != 0) ? 1 : 0;
  
  p = (u8*)&SpiMuxStatus.IN24_2;
  for (i = 0; i < 8; i++)
    p[7-i] = ((status[1] & (1 << i)) != 0) ? 1 : 0;
  
  p = (u8*)&SpiMuxStatus.free7;
  for (i = 0; i < 8; i++)
    p[7-i] = ((status[2] & (1 << i)) != 0) ? 1 : 0;
}



#include "HW.h"

void SPI_MUX_TaskMain(void)
{
  u8 status[3];
    
  // leggo lo stato
  LIS302DL_Write(CMD_STATUS, 0, 0, status);  
  // elaboro i dati letti
  _process_status(status);
	
  if (!_timer_an)
  {
    do_flt(&mux_an_flts[_i_mux_an], mux_an_k[_i_mux_an], (s32)HW.AN_IN.MUX);

    u16 *p = (u16*)&SpiMuxAnalog;
    p[_i_mux_an] = mux_an_flts[_i_mux_an].result;

    _i_mux_an++;
    if (_i_mux_an >= MUX_AN_NUM) _i_mux_an = 0;    
    
    LIS302DL_Write2(CMD_ANALOG, 0x00, _mux_an_seq[_i_mux_an]); // set an channel
		
    // aspetto prima di fare un'altra lettura
    _timer_an = SpiMuxTimerReload;    
  } 
}

void SPI_MUX_Task1ms(void)
{
  if (_timer_an) _timer_an--;
	_mux_in_Task1ms();	
}
