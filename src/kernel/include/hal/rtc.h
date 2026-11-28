#ifndef HAL_RTC_H_
#define HAL_RTC_H_

typedef struct RTCTimeData
{
    u8 seconds;
    u8 minutes;
    u8 hours;
    u8 dayOfMonth;
    u8 month;
    u8 year;
} RTCTimeData_t;

#endif