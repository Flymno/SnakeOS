#ifndef ARCH_CPU_TSS_H_
#define ARCH_CPU_TSS_H_

#include <common/types.h>

typedef struct __attribute__((packed)) TSS
{
    u32 reserved0;
    virt_addr_t rsp0;
    virt_addr_t rsp1;
    virt_addr_t rsp2;
    u64 reserved1;
    virt_addr_t ist[7];
    u64 reserved3;
    u16 reserved4;
    u16 iopb;
} TSS_T;

void tss_init(void);
TSS_T *tss_get(void);
void tss_set_rsp0(virt_addr_t rsp0);

#endif