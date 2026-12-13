#ifndef __DIG_OUT_CONF_H
#define __DIG_OUT_CONF_H


#include "basetypes.h"

typedef enum 
{
  DIG_OUT__CMD_OUT1 = 0,        
  DIG_OUT__CMD_OUT2,            
  DIG_OUT__CMD_OUT3,            
  DIG_OUT__CMD_OUT4,            
	DIG_OUT__LED,                 
  DIG_OUT__H_POWER_IN,					
	DIG_OUT__H_EN,            		
  DIG_OUT__MOTS_ENABLE,         
  DIG_OUT__SENSOR_EN,           
  DIG_OUT__POWER_MAIN,          
  DIG_OUT__POWER_LASER,         
  DIG_OUT__MOTORS_STOPPED,      
  DIG_OUT__CART_CONFIRM,        
	DIG_OUT__BT_RESET,						
  DIG_OUT__DISCO_LED_ORANGE,		
  DIG_OUT__DISCO_LED_RED,				
  DIG_OUT___FREE0,				
  DIG_OUT___FREE1,				
  DIG_OUT__MAIN_COMM_DE,
  DIG_OUT__AUX_COMM_DE,				
  _DIG_OUT_COUNT_      
} t_DIG_OUT_Types;

typedef struct {
/* 00 */ u8 CMD_OUT1;           // PD10
/* 01 */ u8 CMD_OUT2;           // PD9
/* 02 */ u8 CMD_OUT3;           // PD8
/* 03 */ u8 CMD_OUT4;           // PB15
/* 04 */ u8 DEBUG_LED;				  // PB12  led di debug su scheda
/* 05 */ u8 H_POWER_IN;			    // PD13  comando high-side che porta alimentazione al circuito di comando dell'attuatore e dell'uscita H
/* 06 */ u8 H_EN; 						  // PD14  abilita l'H-bridge che comanda l'attuatore (enable di MC 33931)
/* 07 */ u8 MOTORS_EN;          // PE8 
/* 08 */ u8 SENSORS_EN;         // PE3  abilita uscita 5V per i sensori
/* 09 */ u8 POWER_MAIN;			    // PA2  attiva il relay di alimentazione (quando la carica dei cond è completata)
/* 10 */ u8 POWER_LASER;			  // PB13  attiva il laser scanner
/* 11 */ u8 MOTORS_STOPPED;	    // PB14  uscita O5 
/* 12 */ u8 CART_CONFIRM;		    // PA3
/* 13 */ u8 BT_RESET;           // PA15
/* 14 */ u8 DISCO_LED_ORANGE;   // PD13 solo discovery, LED ORANGE
/* 15 */ u8 DISCO_LED_RED;      // PD14 solo discovery, LED RED
/* 16 */ u8 _FREE0;
/* 17 */ u8 _FREE1;
/* 18 */ u8 MAIN_COMM_DE;       // PE1
/* 19 */ u8 AUX_COMM_DE;        // PE0 
} t_DIG_OUT;





#endif
