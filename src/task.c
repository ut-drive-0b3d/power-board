#include <stddef.h>
#include "task.h"
#include "system.h"
#include "SYSTEM_STRUCTS.h"
#include "HW.h"
#include "leds.h"
#include "spi_mux.h"
#include "laser.h"
#include "time_manager.h"
#include "rtc_register.h"
#include "HOST_COMM.h"
#include "MAIN_COMM.h"
#include "supply_manager.h"
#include "motors.h"
#include "hub_motor.h"
#include "appl.h"
#include "buzzer.h"
#include "ext_buzzer.h"
#include "drive_motors.h"

typedef void (*TaskFunction)(void);

typedef struct {
  TaskFunction init;
  TaskFunction main;
  TaskFunction fast;
  u16 periodicity;
} t_Task;

static const t_Task Tasks[] = {
  { System_Init,          System_TaskMain,         NULL,                       0 },
  { SYSTEM_STRUCTS_Init,  NULL,                    SYSTEM_STRUCTS_Task1ms,    1 },
  { HW_Init,              HW_TaskMain,             HW_Task1ms,                1 },
  { TIME_MANAGER_Init,    TIME_MANAGER_TaskMain,   TIME_MANAGER_Task1sec,  1000 },
  { RTC_REGISTER_Init,    RTC_REGISTER_TaskMain,   RTC_REGISTER_Task100ms,  100 },
  { HOST_COMM_Init,       HOST_COMM_TaskMain,      HOST_COMM_Task1ms,         1 },
  { MAIN_COMM_Init,       MAIN_COMM_TaskMain,      MAIN_COMM_Task1ms,         1 },
  { HOST_COMM_UART_Init,  HOST_COMM_UART_TaskMain, HOST_COMM_UART_Task1ms,    1 },
  { DRIVE_MOTORS_Init,    NULL,                    DRIVE_MOTORS_Task1ms,      1 },
  { HUB_MOTOR_Init,       HUB_MOTOR_TaskMain,      HUB_MOTOR_Task1ms,          1 },
  { MOTORS_Init,          NULL,                    MOTORS_Task1ms,            1 },
  { LASER_Init,           NULL,                    LASER_Task1ms,             1 },
  { SUPPLY_MANAGER_Init,  NULL,                    SUPPLY_MANAGER_Task1ms,    1 },
  { BUZZER_Init,          NULL,                    BUZZER_Task1ms,            1 },
  { EXT_BUZZER_Init,      NULL,                    EXT_BUZZER_Task1ms,        1 },
  { LEDS_Init,            NULL,                    LEDS_Task1ms,              1 },
  { SPI_MUX_Init,         SPI_MUX_TaskMain,        SPI_MUX_Task1ms,           1 },
  { APPL_Init,            APPL_TaskMain,           APPL_Task1ms,              1 },
};

enum { TASK_COUNT = sizeof(Tasks) / sizeof(Tasks[0]) };
static volatile u16 task_timers[TASK_COUNT];
static volatile u16 initialized_task_count;

void TASK_Init(void)
{
  initialized_task_count = 0;
  for (u16 i = 0; i < TASK_COUNT; i++)
  {
    task_timers[i] = 0;
    if (Tasks[i].init)
      Tasks[i].init();

    // SysTick can already run when the APP starts directly.
    initialized_task_count = i + 1;
  }
}

void TASK_Main(void)
{
  const u16 count = initialized_task_count;
  for (u16 i = 0; i < count; i++)
  {
    if (Tasks[i].main)
      Tasks[i].main();
  }
}

void TASK_1ms(void)
{
  const u16 count = initialized_task_count;
  for (u16 i = 0; i < count; i++)
  {
    const t_Task *task = &Tasks[i];
    if (!task->fast || task->periodicity == 0)
      continue;

    const u16 remaining = task_timers[i];
    if (remaining > 0)
    {
      task_timers[i] = remaining - 1;
    }
    else
    {
      task_timers[i] = task->periodicity - 1;
      task->fast();
    }
  }
}
