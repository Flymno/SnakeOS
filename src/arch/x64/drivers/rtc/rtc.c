#include <common/types.h>
#include <hal/hal.h>
#include <hal/rtc.h>
#include <memory/heap.h>
#include <arch/hwio/ports.h>
#include <lib/string.h>

#define SecondsReg 0x00
#define MinutesReg 0x02
#define HoursReg 0x04
#define DayOfMonthReg 0x07
#define MonthReg 0x08
#define YearReg 0x09
#define StatusRegA 0x0A
#define StatusRegB 0x0B

static bool isBinary;
static bool is24Hour;

static u8 bcd_to_binary(u8 bcd) {
    return ((bcd >> 4) * 10) + (bcd & 0x0F);
}

static void x64_rtc_init(void) {
    outb(0x70, (0x01 << 7) | (StatusRegB));
    u8 statusBits = inb(0x71);

    isBinary = (statusBits & 0x04) != 0;
    is24Hour = (statusBits & 0x02) != 0;
}

static RTCTimeData_t x64_rtc_current_time(void) {
    RTCTimeData_t readRTC1;
    RTCTimeData_t readRTC2;
    bool matches = false;
    while (!matches) {
        while (true)
        {
            outb(0x70, (0x01 << 7) | (StatusRegA));
            if ((inb(0x71) & 0x80) == 0) {
                break;
            }
        }
        
        outb(0x70, (0x01 << 7) | (SecondsReg));
        readRTC1.seconds = inb(0x71);
        outb(0x70, (0x01 << 7) | (MinutesReg));
        readRTC1.minutes = inb(0x71);
        outb(0x70, (0x01 << 7) | (HoursReg));
        readRTC1.hours = inb(0x71);
        outb(0x70, (0x01 << 7) | (DayOfMonthReg));
        readRTC1.dayOfMonth = inb(0x71);
        outb(0x70, (0x01 << 7) | (MonthReg));
        readRTC1.month = inb(0x71);
        outb(0x70, (0x01 << 7) | (YearReg));
        readRTC1.year = inb(0x71);

        while (true)
        {
            outb(0x70, (0x01 << 7) | (StatusRegA));
            if ((inb(0x71) & 0x80) == 0) {
                break;
            }
        }
        
        outb(0x70, (0x01 << 7) | (SecondsReg));
        readRTC2.seconds = inb(0x71);
        outb(0x70, (0x01 << 7) | (MinutesReg));
        readRTC2.minutes = inb(0x71);
        outb(0x70, (0x01 << 7) | (HoursReg));
        readRTC2.hours = inb(0x71);
        outb(0x70, (0x01 << 7) | (DayOfMonthReg));
        readRTC2.dayOfMonth = inb(0x71);
        outb(0x70, (0x01 << 7) | (MonthReg));
        readRTC2.month = inb(0x71);
        outb(0x70, (0x01 << 7) | (YearReg));
        readRTC2.year = inb(0x71);

        if (readRTC1.seconds == readRTC2.seconds &&
            readRTC1.minutes == readRTC2.minutes &&
            readRTC1.hours == readRTC2.hours &&
            readRTC1.dayOfMonth == readRTC2.dayOfMonth &&
            readRTC1.month == readRTC2.month &&
            readRTC1.year == readRTC2.year) {
            matches = true;
        }
    }

    bool isPm = false;
    if (!is24Hour) {
        isPm = (readRTC1.hours & 0x80) != 0;
        readRTC1.hours &= 0x7F;
    }

    if (!isBinary) {
        readRTC1.seconds = bcd_to_binary(readRTC1.seconds);
        readRTC1.minutes = bcd_to_binary(readRTC1.minutes);
        readRTC1.hours = bcd_to_binary(readRTC1.hours);
        readRTC1.dayOfMonth = bcd_to_binary(readRTC1.dayOfMonth);
        readRTC1.month = bcd_to_binary(readRTC1.month);
        readRTC1.year = bcd_to_binary(readRTC1.year);
    }
    
    if (!is24Hour) {
        if (isPm && readRTC1.hours != 12) {
            readRTC1.hours += 12;
        } else if (!isPm && readRTC1.hours == 12) {
            readRTC1.hours = 0;
        }
    }

    return readRTC1;
}

static status_t control(uint32_t CMD, hal_arg_t in, hal_arg_t out) {
    (void)in;
    
    switch (CMD)
    {
        case CMD_INIT: {
            x64_rtc_init();
            return SUCCESS;
        }

        case CMD_READ: {
            if (!out) {
                return ERR_INVALID_ARG;
            }

            RTCTimeData_t *time = (RTCTimeData_t *)out;
            *time = x64_rtc_current_time();
            return SUCCESS;
        }

        case CMD_IDENT: {
            if (!out) {
                return ERR_INVALID_ARG;
            }

            CmdIdentResponse_t *ident = (CmdIdentResponse_t *)out;
            ident->dev_type = DEV_RTC;
            strcpy(ident->name, "x64 Real Time Clock");
            return SUCCESS;
        }
        
       default:
            return ERR_INVALID_ARG;
    }
}

HALDevice_t* rtc_hal_registration(void) {
    HALDevice_t *devInfo = kmalloc(sizeof(HALDevice_t));
    if (!devInfo) return NULL;
    devInfo->control = control;

    return devInfo;
}