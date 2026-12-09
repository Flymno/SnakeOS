#ifndef ARCH_BOOT_BOOT_INFO_H_
#define ARCH_BOOT_BOOT_INFO_H_

#include <common/boot_info.h>

typedef struct 
{
  u64 addr;
  u64 len;
  u32 type;
  u32 zero;
} x64MemoryRegion_t;

typedef struct x64BootInfo
{
    BootInfo_t base;

    x64MemoryRegion_t x64MemoryMap[MAX_MEMMAP_ENTRIES];
    size_t x64MemoryMapCount;
} x64BootInfo_t;


#endif