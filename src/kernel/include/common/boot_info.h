#ifndef COMMON_BOOT_INFO_H_
#define COMMON_BOOT_INFO_H_

#include <common/types.h>

#define MAX_MEMMAP_ENTRIES 256
#define MEMORY_REGION_USABLE 1
#define MEMORY_REGION_RESERVED 0
typedef struct MemoryRegion
{
    phys_addr_t baseAddr;
    size_t regionLen;
    size_t type;
} MemoryRegion_t;

#define MAX_RESERVED_ENTRIES 256
typedef struct Reserved
{
    phys_addr_t baseAddr;
    size_t reservedLen;
} Reserved_t;

#define MAX_MODULES 64
#define MAX_CMDLINE_LENGTH 64
typedef struct Module
{
    virt_addr_t baseAddr;
    size_t size;
    char cmdLine[MAX_CMDLINE_LENGTH];
} Module_t;

#define MAX_KERNEL_SECTIONS 16
#define KERNEL_SECTION_TYPE_RO (1 << 0)
#define KERNEL_SECTION_TYPE_DATA (1 << 1)
#define KERNEL_SECTION_TYPE_EXEC (1 << 2)
typedef struct KernelSection {
    phys_addr_t base;
    virt_addr_t vBase;
    size_t sectionLen;
    u32 type;
} KernelSection_t;

typedef struct BootInfo
{
    MemoryRegion_t memoryMap[MAX_MEMMAP_ENTRIES];
    size_t memoryMapCount;

    Reserved_t reserved[MAX_RESERVED_ENTRIES];
    size_t reservedCount;

    Module_t modules[MAX_MODULES];
    size_t moduleCount;

    KernelSection_t kernelSection[MAX_KERNEL_SECTIONS];
    size_t kernelSectionCount;
} BootInfo_t;

#endif