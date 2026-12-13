/* SPDX-License-Identifier: MIT */
#ifndef RTC_CLOCK_H
#define RTC_CLOCK_H

#include <stdbool.h>
#include <stdint.h>

/* Returns true when the backup registers need their first initialization. */
bool RTC_CLOCK_Init(void);
void RTC_CLOCK_ConfirmBackupInit(void);
uint32_t RTC_CLOCK_ReadUtc(void);
bool RTC_CLOCK_WriteUtc(uint32_t utc);

#endif
