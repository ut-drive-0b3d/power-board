#include "analog_input_user.h"
#include "system.h"
#include "HW.h"
#include "SYSTEM_DATA.h"
#include "spi_mux.h"
#include "Stats.h"

// ************************************************************
// ************************************************************
// ************************************************************

typedef enum {
	CURRENT_TYPE__MOT2_ALLEGRO = 0,
	CURRENT_TYPE__MOT1_ALLEGRO,
	CURRENT_TYPE__H_FB,
	_CURRENT_TYPE_NUM_
} t_CurrentType;
static s32 _sensor_d[_CURRENT_TYPE_NUM_];
static s32 _sensor_v[_CURRENT_TYPE_NUM_];

typedef struct {
	u16 MOT1_FWD_I;
	u16 MOT1_REV_I;
	u16 MOT2_FWD_I;
	u16 MOT2_REV_I;
	u16 H_FB;
} t_InstantCurrentValues;

__IO t_InstantCurrentValues InstantCurrentValues;

static void _filt2_reset(t_CurrentType c_type)
{
	_sensor_d[c_type] = 0;
	_sensor_v[c_type] = 0;				
}

static u16 _filt2_update(u16 *_raw_values, u16 N, u16 S, u16 X, t_CurrentType c_type, u16 k_filt)
{	
  u16 i, j = S;
  for (i = 0; i < N; i++)
  {		
		_sensor_d[c_type] = _raw_values[j] - (_sensor_v[c_type] >> k_filt);
		_sensor_v[c_type] += _sensor_d[c_type];				
    j += X;
  }
  return (u16)(_sensor_v[c_type] >> k_filt);
}

const u16 _I_TH_LOW = (u16)(((u32)(1050*0xfff))/3300);
static u16 _filtI_update(u16 *_raw_values, u16 N, u16 S, u16 X, t_CurrentType c_type, u16 k_filt)
{	
  u16 i, j = S;
  for (i = 0; i < N; i++)
  {		
		if (_raw_values[j] > _I_TH_LOW)
		{
			_sensor_d[c_type] = _raw_values[j] - (_sensor_v[c_type] >> k_filt);
			_sensor_v[c_type] += _sensor_d[c_type];				
		}
    j += X;
  }
  return (u16)(_sensor_v[c_type] >> k_filt);
}

// ************************************************************

typedef struct {
  s32 curr;
  s32 reg;
  s32 result;
} AdcAnFlt_t;
#define ADC_AN_NUM   8
__IO AdcAnFlt_t adc_an_flts[ADC_AN_NUM];
__IO u8 adc_an_k[ADC_AN_NUM];

static void do_flt(__IO AdcAnFlt_t *f, u8 k, s32 curr)
{
  f->curr = curr;
  f->reg = f->reg - (f->reg >> k) + f->curr;
  f->result = f->reg >> k;
}

void ANALOG_INPUT_USER_Init(void)
{ 
	u16 i;
	for (i = 0; i < _CURRENT_TYPE_NUM_; i++)
	{
		_filt2_reset((t_CurrentType)i);
	}

  adc_an_k[0] = 3; // MOT1_REV
  adc_an_k[1] = 3; // MOT1_FWD
  adc_an_k[2] = 3; // MOT2_REV
  adc_an_k[3] = 3; // MOT2_FWD
  adc_an_k[4] = 3; // MOT1_ALLEGRO
  adc_an_k[5] = 3; // MOT2_ALLEGRO
  adc_an_k[6] = 1; // MUX
  adc_an_k[7] = 2; // H_FB
}

// ************************************************************
// ************************************************************
// ************************************************************

static void _update_board_temp(void)
{
  // Vout = (+15.6(mV/degC) * T(degC)) + 480mV  
  u32 n = (u32)SpiMuxAnalog.ADC_TEMP * 100;
  n -= 48000;
  n /= 156;
  SYSTEM_DATA.BoardTemp = (u16)n;
}
static u16 _calc24(u16 v)
{
  u32 n = (u32)v * 1000;
  n *= (330 + 33);
  n /= 33;
  n /= 1000;
  return (u16)n;
}
static void _update_power_supply(void)
{
  SYSTEM_DATA.PowerSupplies.Main    = _calc24(SpiMuxAnalog.ADC_24V_MAIN);
  SYSTEM_DATA.PowerSupplies.Laser   = _calc24(SpiMuxAnalog.ADC_24V_LASER);
  SYSTEM_DATA.PowerSupplies.Motors  = _calc24(SpiMuxAnalog.ADC_24V_MOTORS);
}
static void _update_analog_status(void)
{
  SYSTEM_DATA.AnalogLevels.IO    = (_calc24(SpiMuxAnalog.IO_SWITCH_STATUS) < 3000) ? LEVEL_LOW : LEVEL_HIGH;
  SYSTEM_DATA.AnalogLevels.OSSD1 = (_calc24(SpiMuxAnalog.ADC_LASER_OSSD1) 	< 1000) ? LEVEL_LOW : LEVEL_HIGH;
  SYSTEM_DATA.AnalogLevels.OSSD2 = (_calc24(SpiMuxAnalog.ADC_LASER_OSSD2) 	< 1000) ? LEVEL_LOW : LEVEL_HIGH;
  SYSTEM_DATA.AnalogLevels.EDM   = (_calc24(SpiMuxAnalog.ADC_LASER_EDM)  	< 1000) ? LEVEL_LOW : LEVEL_HIGH;
}
void ANALOG_INPUT_USER_Task1ms(void)
{ 
  _update_board_temp();
  _update_power_supply();
  _update_analog_status();
}
void ANALOG_INPUT_USER_TaskMain(void)
{  
}

// ************************************************************

static u16 _raw_to_mv(u16 raw)
{
  u32 n;
  n = (u32)raw * (u32)3300;
  n /= 0x0FFF;
	return (u16)n; // risultato in mV
}

static u16 _get_avg_N_delete_X(u16 *v, u8 N, u8 X)
{
  u8 i;
  u32 avg = 0;
  for (i = X/2; i < N-X/2; i++)
  {
    avg += v[i];
  }
  avg /= N - X;
  return avg;
}

// = calcola la media su N punti partendo dall'indice S ogni X valori
// v: vettore di u16 con i punti su cui fare il calcolo
// N: numero di punti da usare
// S: indice di partenza
// X: incremento di posizione
static u16 _calc_avarage(u16 *v, u16 N, u16 S, u16 X)
{
  u16 i, j = S;
  u32 avg = 0;
	for (i = 0; i < N; i++)
  {
    avg += v[j];
		j += X;
  }
  avg /= N;
  return avg;
}

// ************************************************************

void ANALOG_INPUT_USER_Process__MUX(u16 *b)
{  
  do_flt(&adc_an_flts[6], adc_an_k[6], _raw_to_mv(b[0]));
  HW.AN_IN.MUX = adc_an_flts[6].result;

  Stats.AnalogConversion += 1;
}

void ANALOG_INPUT_USER_Process__H_FB(u16 *b)
{  
  do_flt(&adc_an_flts[7], adc_an_k[7], _raw_to_mv(b[0]));
  HW.AN_IN.H_FB = adc_an_flts[7].result;

  Stats.AnalogConversion += 1;
}

void ANALOG_INPUT_USER_Process__MOTs(u16 *b, u8 len)
{
  u8 i;
  u16 *p = (u16 *)&HW.AN_IN;

  for (i = 0; i < len; i++)
  {
    do_flt(&adc_an_flts[i], adc_an_k[i], _raw_to_mv(b[i]));
    p[i] = adc_an_flts[i].result;
  }

  Stats.AnalogConversion += len;
}
