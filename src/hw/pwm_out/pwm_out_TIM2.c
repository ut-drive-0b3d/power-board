#include "pwm_out_TIM2.h"

#define _GPIO_AF_TIMx     GPIO_AF_TIM2
#define _RCC_TIMx         RCC_APB1Periph_TIM2
#define _TIMx             TIM2

// ****************************************************************************
// ****************************************************************************
// ****************************************************************************

typedef enum {
  CH1 = 0,
  CH2,
  CH3,
  CH4,
  _CH_COUNT_
} t_PwmOut;

#define DUTY_MAX 1000

static u16 *_duty; // puntatore ad array di 4 elementi
static u16 _prev_duty[_CH_COUNT_];
static u16 _timer_period = 0;
  
typedef struct {
  u8              enable;
  u32             clk;
  GPIO_TypeDef*   port;
  u16             pin;
  u16             pin_source;
  u16             default_duty;
} t_CH_DEF;

// PA1 - TIM2 CH2 - U_BUZZER

static const t_CH_DEF _CH_DEF[_CH_COUNT_] = {{0, 0,                    (GPIO_TypeDef*)0, 0,           0,                0   },  // CH1
                                             {1, RCC_AHB1Periph_GPIOA, GPIOA,            GPIO_Pin_1, GPIO_PinSource1,   0   },  // CH2
                                             {0, 0,                    (GPIO_TypeDef*)0, 0,           0,                0   },  // CH3
                                             {0, 0,                    (GPIO_TypeDef*)0, 0,           0,                0   },  // CH4
                                             }; 

// ****************************************************************************
// ****************************************************************************
// ****************************************************************************

typedef void (*P_set_compare)(TIM_TypeDef* TIMx, uint32_t compare);
typedef void (*P_oc_init)(TIM_TypeDef* TIMx, TIM_OCInitTypeDef* TIM_OCInitStruct);
typedef void (*P_oc_preload_config)(TIM_TypeDef* TIMx, uint16_t TIM_OCPreload);
  
static const P_oc_init _oc_init[] = {
  &TIM_OC1Init,  
  &TIM_OC2Init,  
  &TIM_OC3Init,  
  &TIM_OC4Init,    
};

static const P_set_compare _set_compare[] = {
  &TIM_SetCompare1,  
  &TIM_SetCompare2,  
  &TIM_SetCompare3,  
  &TIM_SetCompare4,  
};

static const P_oc_preload_config _oc_preload_config[] = {
  &TIM_OC1PreloadConfig,  
  &TIM_OC2PreloadConfig,  
  &TIM_OC3PreloadConfig,  
  &TIM_OC4PreloadConfig,  
};

// ****************************************************************************
// ****************************************************************************
// ****************************************************************************

static void _GPIO_config(void)
{
  GPIO_InitTypeDef s;
  u8 i;
  
  s.GPIO_Mode   = GPIO_Mode_AF;
  s.GPIO_Speed  = GPIO_Speed_100MHz;
  s.GPIO_OType  = GPIO_OType_PP;
  s.GPIO_PuPd   = GPIO_PuPd_UP;
  
  for (i = 0; i < _CH_COUNT_; i++)
  {
    if (_CH_DEF[i].enable)
    {
      //
      RCC_AHB1PeriphClockCmd(_CH_DEF[i].clk, ENABLE);
      //
      s.GPIO_Pin = _CH_DEF[i].pin;
      GPIO_Init(_CH_DEF[i].port, &s); 
      //
      GPIO_PinAFConfig(_CH_DEF[i].port, _CH_DEF[i].pin_source, _GPIO_AF_TIMx);
    }
  }  
}
 
static u16 _get_pulse(u16 duty)
{
  return (u16)(((u32)(duty) * (_timer_period - 1)) / 1000);
}

static void _TIM_config(void)
{
  TIM_TimeBaseInitTypeDef b;
  TIM_OCInitTypeDef o;
	u8 i;
	
  // clock
  RCC_APB1PeriphClockCmd(_RCC_TIMx, ENABLE);

  // time base 
  b.TIM_Prescaler       = 0;
  b.TIM_CounterMode     = TIM_CounterMode_Up;
  b.TIM_Period          = _timer_period;
  b.TIM_ClockDivision   = 0;
  TIM_TimeBaseInit(_TIMx, &b);

  // pwm mode conf
  for (i = 0; i < _CH_COUNT_; i++)
  {
    if (_CH_DEF[i].enable)
    {
      _duty[i] = _CH_DEF[i].default_duty;
      _prev_duty[i] = _duty[i];
      //
      o.TIM_Pulse = _get_pulse(_duty[i]);
      o.TIM_OCMode = TIM_OCMode_PWM1;
      o.TIM_OCPolarity = TIM_OCPolarity_High;	
      o.TIM_OutputState = TIM_OutputState_Enable;
      _oc_init[i](_TIMx, &o);
      _oc_preload_config[i](_TIMx, TIM_OCPreload_Enable);
    }
    else
    {
      _duty[i] = 0;
      _prev_duty[i] = 0;
    }
  }
  
  // ARR
  TIM_ARRPreloadConfig(_TIMx, ENABLE);

  // enable counter
  TIM_Cmd(_TIMx, ENABLE);
}

// ****************************************************************************
// ****************************************************************************
// ****************************************************************************

void PWM_OUT_TIM2_Init(u16 *duty)
{
  // IMPORTANTE !!!
  // questa istruzione va chiamata prima di TIM_config
  _timer_period = ((SystemCoreClock / 2) / 2400) - 1;
  
  _duty = duty;
  
  _GPIO_config();
  _TIM_config();  
}

void PWM_OUT_TIM2_Task1ms(void)
{
  static u8 i;
  
  for (i = 0; i < _CH_COUNT_; i++)
  {
    if (_CH_DEF[i].enable)
    {
      if (_duty[i] > DUTY_MAX) _duty[i] = DUTY_MAX;
      if (_prev_duty[i] != _duty[i])
      {
        _prev_duty[i] = _duty[i];
        _set_compare[i](_TIMx, _get_pulse(_duty[i]));
      }
    }
    else
    {
      _duty[i] = 0;
    }
  } 
}
