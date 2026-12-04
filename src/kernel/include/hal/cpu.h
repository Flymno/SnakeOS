#ifndef HAL_CPU_H_
#define HAL_CPU_H_

#include <common/types.h>

#define CPU_OP_NOP 0
#define CPU_OP_HALT 1
#define CPU_OP_IRQ_ENABLE 2
#define CPU_OP_IRQ_DISABLE 3

typedef struct CpuRequest
{
    u32 op;
} CpuRequest_t;


#endif