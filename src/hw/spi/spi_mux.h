#ifndef __SPI_MUX_H
#define __SPI_MUX_H

#include "system.h"

// ************************************************************
// ************************************************************
// ************************************************************

typedef enum 
{
  MUX_IN__SWITCH1,
	MUX_IN__SWITCH2,
  MUX_IN__SWITCH3,
	MUX_IN__SWITCH4,
  _MUX_IN_COUNT_
} t_MuxInType;

typedef struct {
  t_TRIGGER SWITCH1;
  t_TRIGGER SWITCH2;
  t_TRIGGER SWITCH3;
  t_TRIGGER SWITCH4;
} t_MuxInTriggers;

typedef struct {
  u8  current_state;
  u8  counter;
  u8  triggered:1;
  u8  pressed:1;
  u8  long_pressed:1;
  u8  __free0:3;
  u8  __free1;
  u16 press_time;
  u16 timer;
  u16 timer_reset;
  u16 __free2;  
} t_MuxInStatus;

typedef struct {
  t_MuxInTriggers   Triggers;  
  t_MuxInStatus     Status[_MUX_IN_COUNT_];  
} t_MuxIn;

//extern __IO t_MuxIn MuxIn;

u8 MUX_IN_IsTriggered(t_MuxInType i);
u8 MUX_IN_IsPressed(t_MuxInType i);
u8 MUX_IN_IsLongPressed(t_MuxInType i, u16 press_time_th);

// ************************************************************

#define MUX_IN_ExtButton1_Pressed()         MUX_IN_IsPressed(MUX_IN__SWITCH1)
#define MUX_IN_ExtButton2_Pressed()         MUX_IN_IsPressed(MUX_IN__SWITCH2)
#define MUX_IN_SmallButton_Pressed()        MUX_IN_IsPressed(MUX_IN__SWITCH3)
#define MUX_IN_BigButton_Pressed()          MUX_IN_IsPressed(MUX_IN__SWITCH4)

#define MUX_IN_SmallButton_LongPressed(x)   MUX_IN_IsLongPressed(MUX_IN__SWITCH3, x)
#define MUX_IN_BigButton_LongPressed(x)     MUX_IN_IsLongPressed(MUX_IN__SWITCH4, x)

// ************************************************************
// ************************************************************
// ************************************************************



// se viene modificata questa struttura allora
// bisogna cambiare anche la funzione _process_status
typedef struct {
	u8 thermal_flag;
	u8 reset_flag;
	u8 SWITCH1;
	u8 SWITCH2;
	u8 SWITCH3;
	u8 SWITCH4;
	u8 IN24_4;
	u8 IN24_3;
	u8 IN24_2;
	u8 IN24_1;	
	u8 ADC_LASER_OSSD2;
	u8 ADC_LASER_EDM;
	u8 ADC_24V_MOTORS;	
	u8 ADC_LASER_OSSD1;
	u8 ADC_24V_LASER;
	u8 POWER_LASER_STATUS;
	u8 free7;
	u8 free6;
	u8 ADC_24V_MAIN;
	u8 IO_SWITCH_STATUS;
	u8 IN_HALL;
	u8 POWER_CART;
	u8 ADC_TEMP;
	u8 free0;	
} t_SpiMuxStatus;

typedef struct {
	u16 ADC_TEMP;
	u16 IO_SWITCH_STATUS;
	u16 ADC_24V_MAIN;
	u16 POWER_LASER_STATUS;
	u16 ADC_24V_LASER; // nello schema è ADC_POWER_LASER (alimentazione laser scanner)
	u16 ADC_LASER_OSSD1;
	u16 ADC_24V_MOTORS; // nello schema è ADC_24V_MOT (tensione che alimenta i motori)
	u16 ADC_LASER_EDM;
	u16 ADC_LASER_OSSD2;
  u16 dummy0;
	u16 dummy1;
	u16 dummy3;
} t_SpiMuxAnalog;

void SPI_MUX_Init(void);
void SPI_MUX_TaskMain(void);
void SPI_MUX_Task1ms(void);

extern __IO t_SpiMuxStatus SpiMuxStatus;
extern __IO t_SpiMuxAnalog SpiMuxAnalog;
extern __IO u8 SpiMuxTimerReload;

u8 SPI_MUX_GreenButtonPressed(void); // pulsante grosso
u8 SPI_MUX_BlackButtonPressed(void); // pulsante piccolo

#endif 
