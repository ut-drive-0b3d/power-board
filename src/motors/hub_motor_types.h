#ifndef __HUB_MOTOR_TYPES_H
#define __HUB_MOTOR_TYPES_H

#include "basetypes.h"

typedef enum {
  HUB_MOTOR_STATUS__STOP = 0,
  HUB_MOTOR_STATUS__WAIT_START,
  HUB_MOTOR_STATUS__PREPARE,
  HUB_MOTOR_STATUS__RUN,
  HUB_MOTOR_STATUS__BACK,
  _HUB_MOTOR_STATUS_COUNT_
} t_HubMotorStatus;

typedef enum {
  HUB_MOTOR_RESULT__NONE = 0,
  HUB_MOTOR_RESULT__END_OF_TRAVEL,
  HUB_MOTOR_RESULT__OVER_CURRENT_DOWN,
  HUB_MOTOR_RESULT__OVER_CURRENT_UP,
  HUB_MOTOR_RESULT__TIMEOUT,
  _HUB_MOTOR_RESULT_COUNT_  
} t_HubMotorResult;

typedef struct {
/*  0 */ t_HubMotorStatus status;
/*  1 */ t_HubMotorResult result;  
/*  2 */ s16 target_duty;
/*  4 */ s16 curr_duty;
/*  6 */ s16 x_duty; // = 1 se vado giù, -1 se vado su	
/*  8 */ u8 timer_d;
/*  9 */ u8 start:1;
/*    */ u8 stop:1;	
/* 10 */ u16 timer1;
/* 12 */ u16 timer2;
/* 14 */ u16 timeout;	
/* 16 = size */ 
} t_HubMotorVar;

typedef enum {
  HUB_MOTOR_DIR__DOWN = 0,
  HUB_MOTOR_DIR__UP
} t_HubMotorDir;

#define HUB_MOTOR_TIMEOUT__NONE   0xffff

#endif
