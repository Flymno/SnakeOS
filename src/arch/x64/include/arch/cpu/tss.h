#ifndef ARCH_CPU_TSS_H_
#define ARCH_CPU_TSS_H_

#include <common/types.h>

typedef struct __attribute__((packed)) TSS
{
    u32 reserved0;
    u64 rsp0;
    u64 rsp1;
    u64 rsp2;
    u64 reserved1;
    u64 ist[7];
    u64 reserved3;
    u16 reserved4;
    u16 iopb;
} TSS_T;

TSS_T *tss_get(void);

#endif