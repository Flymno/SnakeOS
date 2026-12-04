#include <common/memory_defs.h>
#include <common/types.h>
#include <drivers/cpu.h>
#include <lib/stdio.h>
#include <panic.h>

#define PANIC_MAX_STACK_FRAMES 16

void kpanic_end(virt_addr_t* fp) {
    printf("\nStack Trace:\n");
    for (size_t i = 0; i < PANIC_MAX_STACK_FRAMES && fp && (virt_addr_t)fp >= KERNEL_MIRROR_BASE; i++) {
        if (!fp[1]) break;
        virt_addr_t retAddr = fp[1] - 1;
        if (!retAddr) break;
        printf("  [%d] %#08x%08x\n", i, (u32)(retAddr >> 32), (u32)retAddr);
        fp = (virt_addr_t*)fp[0];
    }
    
    printf("\n================SYSTEM HALT================\n");
    while (1)
    {
        cpu_halt();
    }
    
}

void kpanic(const char* msg) {
    cpu_irq_disable();

    printf("\n================KERNEL PANIC================\n");
    printf("Reason: %s\n", msg ? msg : "Snek Bit Its Own Tail :(");

    kpanic_end((virt_addr_t*)__builtin_frame_address(0));
}

