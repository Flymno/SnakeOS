#include <common/types.h>
#include <common/memory_defs.h>
#include <arch/drivers/serial.h>
#include <arch/drivers/rtc.h>
#include <arch/drivers/cpu.h>
#include <hal/hal.h>
#include <arch/boot/multiboot2.h>
#include <arch/boot/mmap_parse.h>
#include <memory/pmm.h>
#include <memory/drivers/pmm.h>
#include <kernel.h>

extern char _physStart[], _physEnd[], _vStart[], _vEnd[];

void arch_kinit(u32 multiboot2Magic, u32 multiboot2InfoAddr) {
    if (multiboot2_verify(multiboot2Magic) == SUCCESS) {
	    multiboot2_register_callback(memory_map_multiboot2_init);
        multiboot2_init((virt_addr_t)p2v(multiboot2InfoAddr));
    }

	pmm_init((virt_addr_t)p2v(_physEnd));

    hal_register_device(cpu_hal_registration);
    hal_register_device(pmm_hal_registration);
    hal_register_device(serial_hal_registration);
    hal_register_device(rtc_hal_registration);

    kmain();
}
