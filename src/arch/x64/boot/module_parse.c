#include <common/types.h>
#include <common/memory_defs.h>
#include <arch/boot/multiboot2_consts.h>
#include <arch/boot/boot_info.h>
#include <hal/hal.h>
#include <lib/string.h>

typedef struct
{
  u32 type;
  u32 size;
  u32 mod_start;
  u32 mod_end;
  u8 string[]; 
} Multiboot2TagModule_t;


void module_multiboot2_parse(const void* tag) {
    const Multiboot2TagModule_t* module_tag = tag;

	if(module_tag->type != TAG_MODULE) {
		return;
	}

    x64BootInfo_t* info = (x64BootInfo_t *)HAL->bootInfo;

    if (info->base.moduleCount < MAX_MODULES && info->base.reservedCount < MAX_RESERVED_ENTRIES) {
        Module_t module = (Module_t){
            .baseAddr = (virt_addr_t)p2v((uintptr_t)module_tag->mod_start),
            .size = (size_t)(module_tag->mod_end - module_tag->mod_start)
        };

        info->base.modules[info->base.moduleCount] = module;
        strcpy(info->base.modules[info->base.moduleCount++].cmdLine, (const char *)module_tag->string);

        Reserved_t moduleReservation = (Reserved_t){
            .baseAddr = (phys_addr_t)module_tag->mod_start,
            .reservedLen = module.size
        };

        info->base.reserved[info->base.reservedCount++] = moduleReservation;
    }
}