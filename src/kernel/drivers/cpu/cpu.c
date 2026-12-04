#include <drivers/cpu.h>
#include <hal/hal.h>
#include <hal/cpu.h>

void cpu_halt(void) {
    if (HAL->active_cpu && HAL->active_cpu->control) {
        CpuRequest_t req = (CpuRequest_t){
            .op = CPU_OP_HALT
        };

        HAL->active_cpu->control(CMD_CTRL, (hal_arg_t)&req, (hal_arg_t)0);
    }
}

void cpu_irq_enable(void) {
    if (HAL->active_cpu && HAL->active_cpu->control) {
        CpuRequest_t req = (CpuRequest_t){
            .op = CPU_OP_IRQ_ENABLE
        };

        HAL->active_cpu->control(CMD_CTRL, (hal_arg_t)&req, (hal_arg_t)0);
    }
}

void cpu_irq_disable(void) {
    if (HAL->active_cpu && HAL->active_cpu->control) {
        CpuRequest_t req = (CpuRequest_t){
            .op = CPU_OP_IRQ_DISABLE
        };

        HAL->active_cpu->control(CMD_CTRL, (hal_arg_t)&req, (hal_arg_t)0);
    }
}