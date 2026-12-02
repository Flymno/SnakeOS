#include <hal/hal.h>
#include <common/types.h>
#include <lib/string.h>
#include <memory/heap.h>

static status_t control(u32 CMD, hal_arg_t in, hal_arg_t out) {
    (void)in;

    switch (CMD)
    {
        case CMD_INIT: {
            return SUCCESS;
        }
        
        case CMD_IDENT: {
            if (!out) {
                return ERR_INVALID_ARG;
            }

            CmdIdentResponse_t *ident = (CmdIdentResponse_t *)out;
            ident->dev_type = DEV_CPU;
            strcpy(ident->name, "x64 CPU Architecture");
            return SUCCESS;
        }

        default:
            return ERR_INVALID_ARG;
    }
}

HALDevice_t* cpu_hal_registration(void) {
    HALDevice_t *devInfo = kmalloc(sizeof(HALDevice_t));
    if (!devInfo) return NULL;
    devInfo->control = control;

    return devInfo;
}