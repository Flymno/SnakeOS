#include <common/types.h>
#include <common/memory_defs.h>
#include <arch/drivers/serial.h>
#include <arch/drivers/rtc.h>
#include <arch/drivers/cpu.h>
#include <hal/hal.h>
#include <arch/boot/multiboot2.h>
#include <arch/boot/mmap_parse.h>
#include <arch/boot/module_parse.h>
#include <arch/boot/boot_info.h>
#include <memory/pmm.h>
#include <memory/drivers/pmm.h>
#include <kernel.h>

extern char _physStart[], _vStart[], _vEnd[],
            _textStart[], _physTextStart[], _textEnd[],
            _roStart[], _physRoStart[], _roEnd[],
            _dataStart[], _physDataStart[], _dataEnd[];

static x64BootInfo_t gBootInfo;

void arch_kinit(u32 multiboot2Magic, u32 multiboot2InfoAddr) {
    HAL->bootInfo = (void *)&gBootInfo;

    if (multiboot2_verify(multiboot2Magic) == SUCCESS) {
	    multiboot2_register_callback(memory_map_multiboot2_parse);
        multiboot2_register_callback(module_multiboot2_parse);
        multiboot2_init((virt_addr_t)p2v(multiboot2InfoAddr));
    } else {
        return;
    }

    Reserved_t nullPage = (Reserved_t){
        .baseAddr = (phys_addr_t)0x0,
        .reservedLen = (size_t)(PAGE_SIZE)
    };
    gBootInfo.base.reserved[gBootInfo.base.reservedCount++] = nullPage;

    Reserved_t kernelRegion = (Reserved_t){
        .baseAddr = (phys_addr_t)_physStart,
        .reservedLen = (size_t)((uintptr_t)_vEnd - (uintptr_t)_vStart)
    };
    gBootInfo.base.reserved[gBootInfo.base.reservedCount++] = kernelRegion;

    Reserved_t multiboot2Region = (Reserved_t){
        .baseAddr = (phys_addr_t)multiboot2InfoAddr,
        .reservedLen = (size_t)(*(u32 *)p2v(multiboot2InfoAddr))
    };
    gBootInfo.base.reserved[gBootInfo.base.reservedCount++] = multiboot2Region;

    KernelSection_t textSection = (KernelSection_t){
        .base = (phys_addr_t)_physTextStart,
        .vBase = (virt_addr_t)_textStart,
        .sectionLen = (size_t)((virt_addr_t)_textEnd - (virt_addr_t)_textStart),
        .type = KERNEL_SECTION_TYPE_EXEC
    };
    gBootInfo.base.kernelSection[gBootInfo.base.kernelSectionCount++] = textSection;

    KernelSection_t roSection = (KernelSection_t){
        .base = (phys_addr_t)_physRoStart,
        .vBase = (virt_addr_t)_roStart,
        .sectionLen = (size_t)((virt_addr_t)_roEnd - (virt_addr_t)_roStart),
        .type = KERNEL_SECTION_TYPE_RO
    };
    gBootInfo.base.kernelSection[gBootInfo.base.kernelSectionCount++] = roSection;

    KernelSection_t dataSection = (KernelSection_t){
        .base = (phys_addr_t)_physDataStart,
        .vBase = (virt_addr_t)_dataStart,
        .sectionLen = (size_t)((virt_addr_t)_dataEnd - (virt_addr_t)_dataStart),
        .type = KERNEL_SECTION_TYPE_DATA
    };
    gBootInfo.base.kernelSection[gBootInfo.base.kernelSectionCount++] = dataSection;

	pmm_init();

    hal_register_device(cpu_hal_registration);
    hal_register_device(pmm_hal_registration);
    hal_register_device(serial_hal_registration);
    hal_register_device(rtc_hal_registration);

    kmain();
}