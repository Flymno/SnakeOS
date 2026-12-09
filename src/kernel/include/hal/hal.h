#ifndef HAL_HAL_H_
#define HAL_HAL_H_

#include <common/types.h>

#define HAL_DEV_NAME_MAX 64

/* Command Definitions */
#define CMD_NOP 0
#define CMD_PUT 1
#define CMD_WRITE 2
#define CMD_GET 3
#define CMD_READ 4
#define CMD_INIT 5
#define CMD_IDENT 6
#define CMD_CTRL 7

/* Device Definitions */
#define DEV_NONE 0
#define DEV_CONSOLE 1
#define DEV_RTC 2
#define DEV_CPU 3
#define DEV_MMU 4
#define DEV_INTERRUPT_HANDLER 5
#define DEV_PAGE_PROVIDER 6


/* Command Data Defitions */
typedef struct CmdIdentResponse
{
    u32 dev_type;
    char name[HAL_DEV_NAME_MAX];
} CmdIdentResponse_t;


typedef struct HALDevice_t
{
    status_t (*control)(u32 CMD, hal_arg_t in, hal_arg_t out);
} HALDevice_t;

typedef struct
{
    void* bootInfo;
    HALDevice_t* active_console;
    HALDevice_t* active_rtc;
    HALDevice_t* active_cpu;
    HALDevice_t* active_mmu;
    HALDevice_t* active_interrupt_handler;
    HALDevice_t* active_page_provider;
} HAL_t;

typedef HALDevice_t* (*hal_registration_callback_t)();
typedef bool (*hal_device_callback_t)(const HALDevice_t *device);

extern HAL_t* HAL;

status_t hal_register_device(hal_registration_callback_t cb);
void hal_foreach_device(hal_device_callback_t cb);

#endif