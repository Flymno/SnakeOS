#include <arch/cpu/tss.h>
#include <lib/string.h>

static TSS_T tss;

void tss_init(void) {
    memset(&tss, 0, sizeof(tss));
}

TSS_T *tss_get(void) {
    return &tss;
}