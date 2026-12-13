#include "time_manager.h"
#include <stdlib.h>
#include <string.h>
#include "rtc_clock.h"

#include "SYSTEM_DATA.h"
#include "system.h"

//#include "EEvar.h"
//#define _EE_WORK_DAY   						EEvar.WorkDay

// ************************************************************************************************

typedef struct {
  u32 start;
  u32 stop;
} t_TimeRange;

#define FIRST_DAY_2010    1262304000 // 01.01.2010 00:00:00
#define FIRST_DAY_2011    1293840000 // 01.01.2011 00:00:00

// Transizioni italiane dell'ora legale, alle 01:00 UTC.
static const t_TimeRange _ranges[] = {
  { 1364691600u, 1382835600u }, // 31/03/2013 - 27/10/2013
  { 1396141200u, 1414285200u }, // 30/03/2014 - 26/10/2014
  { 1427590800u, 1445734800u }, // 29/03/2015 - 25/10/2015
  { 1459040400u, 1477789200u }, // 27/03/2016 - 30/10/2016
  { 1490490000u, 1509238800u }, // 26/03/2017 - 29/10/2017
  { 1521939600u, 1540688400u }, // 25/03/2018 - 28/10/2018
  { 1553994000u, 1572138000u }, // 31/03/2019 - 27/10/2019
  { 1585443600u, 1603587600u }, // 29/03/2020 - 25/10/2020
  { 1616893200u, 1635642000u }, // 28/03/2021 - 31/10/2021
  { 1648342800u, 1667091600u }, // 27/03/2022 - 30/10/2022
  { 1679792400u, 1698541200u }, // 26/03/2023 - 29/10/2023
  { 1711846800u, 1729990800u }, // 31/03/2024 - 27/10/2024
  { 1743296400u, 1761440400u }, // 30/03/2025 - 26/10/2025
  { 1774746000u, 1792890000u }, // 29/03/2026 - 25/10/2026
  { 1806195600u, 1824944400u }, // 28/03/2027 - 31/10/2027
  { 1837645200u, 1856394000u }, // 26/03/2028 - 29/10/2028
  { 1869094800u, 1887843600u }, // 25/03/2029 - 28/10/2029
  { 1901149200u, 1919293200u }, // 31/03/2030 - 27/10/2030
  { 1932598800u, 1950742800u }, // 30/03/2031 - 26/10/2031
  { 1964048400u, 1982797200u }, // 28/03/2032 - 31/10/2032
  { 1995498000u, 2014246800u }, // 27/03/2033 - 30/10/2033
  { 2026947600u, 2045696400u }, // 26/03/2034 - 29/10/2034
  { 2058397200u, 2077146000u }, // 25/03/2035 - 28/10/2035
  { 2090451600u, 2108595600u }, // 30/03/2036 - 26/10/2036
  { 2121901200u, 2140045200u }, // 29/03/2037 - 25/10/2037
  { 2153350800u, 2172099600u }, // 28/03/2038 - 31/10/2038
  { 2184800400u, 2203549200u }, // 27/03/2039 - 30/10/2039
  { 2216250000u, 2234998800u }, // 25/03/2040 - 28/10/2040
};

#define RANGES_SIZE sizeof(_ranges)/sizeof(t_TimeRange)

static const u32 _UTC_OFFSET = 1 * 3600; // +1h per l'italia

__IO u8 time_manager_first_time_init = 0;
u8 TIME_MANAGER_IsFirstTimeInit(void)
{
	return (u8)time_manager_first_time_init;
}

void TIME_MANAGER_Init(void)
{
  time_manager_first_time_init = RTC_CLOCK_Init();
  const u32 utc = RTC_CLOCK_ReadUtc();
  SYSTEM_DATA.UTCseconds = (utc >= FIRST_DAY_2011) ? utc : 0;
}

static u8 _in_range(u32 t)
{
  u8 i;
  for (i = 0; i < RANGES_SIZE; i++)
    if ((t >= _ranges[i].start) && (t < _ranges[i].stop))
      return 1;
  return 0;
}

// this array represents the number of days in one non-leap year at the beginning of each month.
static u16 DaysToMonth[13] = { 0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334, 365 };

void SUPPRESS_UNUSED(void *v)
{
}

static void _convert_time(u32 binary, t_LocalTime *local_time) 
{
  u32 hour;
  u32 day;
  u32 minute;
  u32 second;
  u32 month;
  u32 year;
  u32 whole_minutes;
  u32 whole_hours;
  u32 whole_days;
  u32 whole_days_since_1968;
  u32 leap_year_periods;
  u32 days_since_current_lyear;
  u32 whole_years;
  u32 days_since_first_of_year;
  u32 days_to_month;
  //u32 day_of_week;

  whole_minutes = binary / 60;
  second = binary - (60 * whole_minutes); // leftover seconds
  whole_hours = whole_minutes / 60;
  minute = whole_minutes - (60 * whole_hours); // leftover minutes
  whole_days = whole_hours / 24;
  hour = whole_hours - (24 * whole_days); // leftover hours
  whole_days_since_1968 = whole_days + 365 + 366;
  leap_year_periods = whole_days_since_1968 / ((4 * 365) + 1);
  days_since_current_lyear = whole_days_since_1968 % ((4 * 365) + 1);
  // if days are after a current leap year then add a leap year period
  if ((days_since_current_lyear >= (31 + 29))) leap_year_periods++;
  whole_years = (whole_days_since_1968 - leap_year_periods) / 365;
  days_since_first_of_year = whole_days_since_1968 - (whole_years * 365) - leap_year_periods;
  if ((days_since_current_lyear <= 365) && (days_since_current_lyear >= 60)) days_since_first_of_year++;
  year = whole_years + 68;
  // setup for a search for what month it is based on how many days have past within the current year
  month = 13;
  days_to_month = 366;
  while (days_since_first_of_year < days_to_month)
  {
    month--;
    days_to_month = DaysToMonth[month];
    if ((month >= 2) && ((year % 4) == 0)) days_to_month++;
  }
  day = days_since_first_of_year - days_to_month + 1;
  //day_of_week = (whole_days + 4) % 7;
	
  local_time->h = hour; 			          /* hours since midnight - [0,23] */
  local_time->m = minute; 		          /* minutes after the hour - [0,59] */
  local_time->s = second; 		          /* seconds after the minute - [0,59] */    
  local_time->D = day; 				          /* day of the month - [1,31] */
  local_time->M = month + 1; 	          /* months since January - [0,11] */
  local_time->Y = year + 1900 - 2000;   /* years since 2000 */		
  local_time->DaysSince1Jan = days_since_first_of_year; /* days since January 1 - [0,365] */
}

// ****************************************************************************
// ****************************************************************************
// ****************************************************************************

#ifdef _EE_WORK_DAY
static u8 _in_timerange(t_EE_TimeRange *r)
{
  u16 now = (u16)SYSTEM_DATA.LocalTime.h * 60 + SYSTEM_DATA.LocalTime.m;
  u16 t0  = (u16)r->hStart * 60 + r->mStart;
  u16 t1  = (u16)r->hStop  * 60 + r->mStop;  
  return ((t0 <= now) && (now < t1));
}
#endif

u8 TIME_MANAGER_IsPauseTime(void)
{
#ifdef _EE_WORK_DAY
	u8 i;
	if (!SYSTEM_DATA.LocalTime.SecondsSince70) return 0;
	if (!TIME_MANAGER_IsWorkTime()) return 0;
	for (i = 0; i < TIME_MANAGER_BREAKS_NUM; i++)
		if (_in_timerange(&_EE_WORK_DAY.Breaks[i]))
			return 1;
#endif
  return 0;
}

// se ora di inizio = 00:00 e ora di fine = 00:00 -> controllo orario di lavoro disabilitato
u8 TIME_MANAGER_IsWorkTime(void)
{  
#ifdef _EE_WORK_DAY
	if ((_EE_WORK_DAY.Day.hStart == 0) &&
			(_EE_WORK_DAY.Day.mStart == 0) &&
			(_EE_WORK_DAY.Day.hStop  == 0) &&
			(_EE_WORK_DAY.Day.mStop  == 0)) return 1;		
	if (!SYSTEM_DATA.LocalTime.SecondsSince70) return 1;
	return (_in_timerange(&_EE_WORK_DAY.Day));
#else
	return 1;
#endif	
}

// ****************************************************************************
// ****************************************************************************
// ****************************************************************************

void TIME_MANAGER_Task1sec(void)
{
  u32 sec = 0;
  	
  if (SYSTEM_DATA.UTCseconds)
  {
    SYSTEM_DATA.UTCseconds++;
  
    sec = SYSTEM_DATA.UTCseconds + _UTC_OFFSET;
    if (_in_range(SYSTEM_DATA.UTCseconds)) sec += 3600;
    
		_convert_time(sec, &SYSTEM_DATA.LocalTime);

		SYSTEM_DATA.LocalTime.SecondsSince70 = sec;
    
    SYSTEM_DATA.LocalTime.WorkTime   = TIME_MANAGER_IsWorkTime();
    SYSTEM_DATA.LocalTime.PauseTime  = TIME_MANAGER_IsPauseTime();
  }
  else
  {
    // questo viene inviato anche nei log
    SYSTEM_DATA.LocalTime.SecondsSince70 = 0;
    
    SYSTEM_DATA.LocalTime.WorkTime   = 1;
    SYSTEM_DATA.LocalTime.PauseTime  = 0;
  }
}

void TIME_MANAGER_TaskMain(void)
{
	if (SYSTEM_DATA.WriteUtcTimeToRtc == ACTION_VALUE__GO)
	{
		TIME_MANAGER_WriteUtcTimeToRtc();
		SYSTEM_DATA.WriteUtcTimeToRtc = ACTION_VALUE__NONE;
	}
}

void TIME_MANAGER_SetUtcTime(u8 *b, u16 len)
{
  #define TIME_LOCAL_BUFFER_SIZE 24
  char time_local_buffer[TIME_LOCAL_BUFFER_SIZE];
  long long rtc;
  
  // ci vuole >= perch� in posizione len vado a mettere il fine stringa!
  if (len >= TIME_LOCAL_BUFFER_SIZE) return;
  
  memcpy(time_local_buffer, b, len);
  time_local_buffer[len] = 0;
          
  rtc = strtoll(time_local_buffer, NULL, 10);
  if (rtc >= FIRST_DAY_2010 && rtc <= U32_MAX)
  {
    SYSTEM_DATA.UTCseconds = (u32)rtc;
  }
}

void TIME_MANAGER_WriteUtcTimeToRtc(void)
{
  RTC_CLOCK_WriteUtc(SYSTEM_DATA.UTCseconds);
}

u8 TIME_MANAGER_IsUtcTimeSet(void)
{
  return (SYSTEM_DATA.UTCseconds > 0);
}
