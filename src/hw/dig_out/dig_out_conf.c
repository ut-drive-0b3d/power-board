#include "dig_out_conf.h"
#include "dig_out_types.h"
#include "system.h"

const t_DIG_OUT_GPIO DIG_OUT_GPIO[_DIG_OUT_COUNT_] = {
	{RCC_AHB1Periph_GPIOD, GPIOD, 		GPIO_Pin_10, 	0, 1}, // CMD_OUT1
	{RCC_AHB1Periph_GPIOD, GPIOD, 		GPIO_Pin_9,  	0, 1}, // CMD_OUT2  
	{RCC_AHB1Periph_GPIOD, GPIOD, 		GPIO_Pin_8,  	0, 1}, // CMD_OUT3  
	{RCC_AHB1Periph_GPIOB, GPIOB, 		GPIO_Pin_15, 	0, 1}, // CMD_OUT4  
	{RCC_AHB1Periph_GPIOB, GPIOB, 		GPIO_Pin_12, 	0, 1}, // LED 
	{RCC_AHB1Periph_GPIOD, GPIOD, 		GPIO_Pin_13, 	0, 1}, // H_POWER_IN
	{RCC_AHB1Periph_GPIOD, GPIOD, 		GPIO_Pin_14, 	0, 1}, // H_EN
	{RCC_AHB1Periph_GPIOE, GPIOE, 		GPIO_Pin_8,  	0, 1}, // MOTS_ENABLE
	{RCC_AHB1Periph_GPIOE, GPIOE, 		GPIO_Pin_3,  	0, 1}, // SENSOR_EN
	{RCC_AHB1Periph_GPIOA, GPIOA, 		GPIO_Pin_2,  	0, 1}, // POWER_MAIN
	{RCC_AHB1Periph_GPIOB, GPIOB, 		GPIO_Pin_13, 	0, 1}, // POWER_LASER
	{RCC_AHB1Periph_GPIOB, GPIOB, 		GPIO_Pin_14, 	0, 1}, // MOTORS_STOPPED
	{RCC_AHB1Periph_GPIOA, GPIOA, 		GPIO_Pin_3,  	0, 1}, // CART_CONFIRM
	{RCC_AHB1Periph_GPIOA, GPIOA, 		GPIO_Pin_15, 	0, 1}, // BT_RESET
	{										0, PORT_NULL,	0,  				 	0, 0},
  {										0, PORT_NULL,	0,  				 	0, 0},
  {										0, PORT_NULL,	0,  				 	0, 0},
  {										0, PORT_NULL,	0,  				 	0, 0},
	{RCC_AHB1Periph_GPIOE, GPIOE, 		GPIO_Pin_1, 	0, 1}, // MAIN_COMM_DE
	{RCC_AHB1Periph_GPIOE, GPIOE, 		GPIO_Pin_0, 	0, 1}, // AUX_COMM_DE
};  
