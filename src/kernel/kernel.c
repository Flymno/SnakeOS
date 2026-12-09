#include <common/types.h>
#include <common/boot_info.h>
#include <common/memory_defs.h>
#include <hal/hal.h>
#include <hal/rtc.h>
#include <lib/stdio.h>
#include <memory/heap.h>
#include <kernel.h>
#include <panic.h>
#include <memory/pmm.h>

static void memory_map_dump(void) {
    BootInfo_t* info = (BootInfo_t *)HAL->bootInfo;

    printf("\n--- System Memory Map ---\n");
    printf("Base Address         | Length               | Status\n");
    printf("------------------------------------------------------------\n");
    
    for (size_t i = 0; i < info->memoryMapCount; i++) {
        MemoryRegion_t* region = &info->memoryMap[i];

        const char* status = (region->type == MEMORY_REGION_USABLE) ? "USABLE" : "RESERVED";
    
        printf("%#08x%08x | %#08x%08x | %s\n", 
            (u32)(region->baseAddr >> 32), (u32)region->baseAddr,
            (u32)(region->regionLen >> 32), (u32)region->regionLen,
            status);
    }
}

static bool hal_device_dump_callback(const HALDevice_t* device) {
    CmdIdentResponse_t ident = {0};
    if (IS_ERR(device->control(CMD_IDENT, (hal_arg_t)0, (hal_arg_t)&ident))) {
        return false;
    }
    printf("Found Device: %s\n", ident.name);
    return false;
}

static void hal_device_dump(void) {
    hal_foreach_device(hal_device_dump_callback);
}

void kmain(void) {
    hal_device_dump();

    printf("\n---------- Welcome To SnakeOS ----------\n");

    RTCTimeData_t bootTime;
    HAL->active_rtc->control(CMD_READ, (hal_arg_t)0, (hal_arg_t)&bootTime);
    printf("Boot time: 20%02u-%02u-%02u %02u:%02u:%02u\n", bootTime.year, bootTime.month, bootTime.dayOfMonth, bootTime.hours, bootTime.minutes, bootTime.seconds);

    memory_map_dump();
    printf("\n");

    phys_addr_t testNorm = pmm_alloc(1, MEM_ZONE_NORMAL);
    phys_addr_t testDMA32 = pmm_alloc(1, MEM_ZONE_DMA32);
    phys_addr_t testDMA = pmm_alloc(1, MEM_ZONE_DMA);

    printf("Normal alloc test: %#08x%08x \n", (u32)(testNorm >> 32), (u32)testNorm);
    printf("DMA32 alloc test: %#08x%08x \n", (u32)(testDMA32 >> 32), (u32)testDMA32);
    printf("DMA alloc test: %#08x%08x \n", (u32)(testDMA >> 32), (u32)testDMA);

    pmm_free(testNorm, 1);
    pmm_free(testDMA32, 1);
    pmm_free(testDMA, 1);

    phys_addr_t reallocNorm = pmm_alloc(1, MEM_ZONE_NORMAL);

    for (size_t i = 0 ; i < 100; i++) {
        phys_addr_t alloc = pmm_alloc(1, MEM_ZONE_NORMAL);
    }

    printf("Realloc test (should match 0x10000A000): %#08x%08x\n", (u32)(reallocNorm >> 32), (u32)reallocNorm);

    __asm__ volatile ("int3");
    kpanic("Reached End of kmain()!");
}