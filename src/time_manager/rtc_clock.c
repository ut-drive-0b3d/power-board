/* SPDX-License-Identifier: MIT */
#include "rtc_clock.h"

#include "stm32f4xx_pwr.h"
#include "stm32f4xx_rcc.h"
#include "stm32f4xx_rtc.h"

/* Keep the on-device backup format used by earlier firmware. */
#define BACKUP_INITIALIZED 0x1234u
#define BACKUP_HAS_UTC 0x4321u
#define UNIX_2000 946684800u
#define UNIX_END_2099 4102444799u
#define SECONDS_PER_DAY 86400u
#define LSE_STARTUP_POLLS 100000000u

/* Days before each month in a common year, plus the end of the year. */
static const uint16_t month_start[] = {
  0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334, 365
};
static bool clock_ready;

/* The hardware calendar represents years 2000 through 2099. */
static uint32_t days_before_year(uint32_t year)
{
  return 365u * year + (year + 3u) / 4u;
}

static uint32_t days_before_month(uint32_t year, uint32_t month)
{
  return month_start[month - 1u] + ((year % 4u == 0u && month > 2u) ? 1u : 0u);
}

static uint32_t bcd(uint32_t value)
{
  return ((value / 10u) << 4) | (value % 10u);
}

static bool write_calendar(uint32_t utc, bool configure)
{
  const uint32_t seconds = utc % SECONDS_PER_DAY;
  const uint32_t elapsed_days = (utc - UNIX_2000) / SECONDS_PER_DAY;
  /* Monday = 1, and 2000-01-01 was Saturday. */
  const uint32_t weekday = (elapsed_days + 5u) % 7u + 1u;
  uint32_t year = elapsed_days / 365u;
  if (days_before_year(year) > elapsed_days)
    year--;

  const uint32_t day_of_year = elapsed_days - days_before_year(year);
  uint32_t month = 1;
  while (day_of_year >= days_before_month(year, month + 1u))
    month++;
  const uint32_t day = day_of_year - days_before_month(year, month) + 1u;

  RTC_WriteProtectionCmd(DISABLE);
  const ErrorStatus entered = RTC_EnterInitMode();
  if (entered == SUCCESS)
  {
    if (configure)
    {
      RTC->CR &= ~(RTC_CR_FMT | RTC_CR_BYPSHAD);
      /* 32,768 Hz LSE divided by 32 and 1024 gives 1 Hz. */
      RTC->PRER = 1023u;
      RTC->PRER = (31u << 16) | 1023u;
    }

    /* Update both calendar registers while the counter is stopped (RM0090). */
    RTC->TR = (bcd(seconds / 3600u) << 16) |
              (bcd(seconds / 60u % 60u) << 8) | bcd(seconds % 60u);
    RTC->DR = (bcd(year) << 16) | (weekday << 13) | (bcd(month) << 8) | bcd(day);
  }
  RTC_ExitInitMode();
  RTC_WriteProtectionCmd(ENABLE);

  return entered == SUCCESS && RTC_WaitForSynchro() == SUCCESS;
}

bool RTC_CLOCK_Init(void)
{
  clock_ready = false;
  RCC_APB1PeriphClockCmd(RCC_APB1Periph_PWR, ENABLE);
  /* Other tasks also write to the backup registers. */
  PWR_BackupAccessCmd(ENABLE);

  const uint32_t source = RCC->BDCR & RCC_BDCR_RTCSEL;
  if (source != 0u && source != RCC_RTCCLKSource_LSE)
    return false;

  if ((RCC->BDCR & RCC_BDCR_LSEON) == 0u)
    RCC_LSEConfig(RCC_LSE_ON);

  /* Bound the startup wait even when interrupts are still masked. */
  uint32_t remaining = LSE_STARTUP_POLLS;
  while (RCC_GetFlagStatus(RCC_FLAG_LSERDY) == RESET)
  {
    if (--remaining == 0u)
      return false;
  }

  if (source == 0u)
    RCC_RTCCLKConfig(RCC_RTCCLKSource_LSE);
  RCC_RTCCLKCmd(ENABLE);

  const uint32_t status = RTC->BKP19R;
  if (status == BACKUP_INITIALIZED || status == BACKUP_HAS_UTC)
  {
    clock_ready = RTC_WaitForSynchro() == SUCCESS;
    return false;
  }

  clock_ready = write_calendar(UNIX_2000, true);
  return clock_ready;
}

void RTC_CLOCK_ConfirmBackupInit(void)
{
  RTC->BKP19R = BACKUP_INITIALIZED;
}

uint32_t RTC_CLOCK_ReadUtc(void)
{
  if (!clock_ready)
    return 0;

  RTC_TimeTypeDef time;
  RTC_DateTypeDef date;
  for (unsigned int attempt = 0; attempt < 3; attempt++)
  {
    /* ES0182: verify the subsecond value around the calendar snapshot. */
    const uint32_t subsecond = RTC->SSR;
    RTC_GetTime(RTC_Format_BIN, &time);
    RTC_GetDate(RTC_Format_BIN, &date);
    const uint32_t next_subsecond = RTC->SSR;
    (void)RTC->DR; /* Release the shadow registers after the second SSR read. */
    if (subsecond != next_subsecond)
      continue;

    const uint32_t year = date.RTC_Year;
    const uint32_t month = date.RTC_Month;
    const uint32_t day = date.RTC_Date;
    if (year > 99u || month < 1u || month > 12u || day < 1u ||
        day > days_before_month(year, month + 1u) - days_before_month(year, month) ||
        time.RTC_Hours >= 24u || time.RTC_Minutes >= 60u || time.RTC_Seconds >= 60u)
      return 0;

    const uint32_t days = days_before_year(year) + days_before_month(year, month) + day - 1u;
    return UNIX_2000 + days * SECONDS_PER_DAY +
           time.RTC_Hours * 3600u + time.RTC_Minutes * 60u + time.RTC_Seconds;
  }
  return 0;
}

bool RTC_CLOCK_WriteUtc(uint32_t utc)
{
  if (!clock_ready || utc < UNIX_2000 || utc > UNIX_END_2099 || !write_calendar(utc, false))
    return false;

  RTC->BKP19R = BACKUP_HAS_UTC;
  return true;
}
