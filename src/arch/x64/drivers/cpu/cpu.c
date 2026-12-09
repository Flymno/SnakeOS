#include <hal/hal.h>
#include <hal/cpu.h>
#include <common/types.h>
#include <lib/string.h>
#include <memory/heap.h>
#include <arch/cpu/gdt.h>
#include <arch/cpu/tss.h>
#include <arch/cpu/idt.h>
#include <arch/drivers/cpu.h>

static status_t control(u32 CMD, hal_arg_t in, hal_arg_t out) {
    switch (CMD)
    {
        case CMD_INIT: {
            tss_init();
            gdt_init();
            idt_init();
            return SUCCESS;
        }
        
        case CMD_CTRL: {
            if (!in) {
                return ERR_INVALID_ARG;
            }

            CpuRequest_t *req = (CpuRequest_t *)in;
            switch (req->op)
            {
                case CPU_OP_NOP: {
                    return SUCCESS;
                }

                case CPU_OP_HALT: {
                    __asm__ volatile("hlt");
                    return SUCCESS;
                }

                case CPU_OP_IRQ_ENABLE: {
                    __asm__ volatile("sti" ::: "memory");
                    return SUCCESS;
                }

                case CPU_OP_IRQ_DISABLE: {
                    __asm__ volatile("cli" ::: "memory");
                    return SUCCESS;
                }
                
                default: {
                    return ERR_INVALID_ARG;
                }
            }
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