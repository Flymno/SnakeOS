#include <arch/cpu/tss.h>
#include <lib/string.h>

#define IST_STACK_SIZE 4096

extern char stack_top[];

static TSS_T tss;
static u8 doubleFaultStack[IST_STACK_SIZE] __attribute__((aligned(16)));
static u8 nmiStack[IST_STACK_SIZE] __attribute__((aligned(16)));

void tss_init(void) {
    memset(&tss, 0, sizeof(tss));
    tss.rsp0 = (virt_addr_t)stack_top;
    tss.ist[0] = (virt_addr_t)(doubleFaultStack + IST_STACK_SIZE);
    tss.ist[1] = (virt_addr_t)(nmiStack + IST_STACK_SIZE);
    tss.iopb = sizeof(TSS_T);
}

TSS_T *tss_get(void) {
    return &tss;
}

void tss_set_rsp0(virt_addr_t rsp0) {
    tss.rsp0 = rsp0;
}