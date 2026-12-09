#include <common/types.h>
#include <arch/boot/multiboot2_consts.h>
#include <arch/boot/boot_info.h>
#include <hal/hal.h>

/* ---------------- Internal Types ---------------- */
typedef struct
{
  u32 type;
  u32 size;
  u32 entrySize;
  u32 entryVersion;
  x64MemoryRegion_t entries[];  
} Multiboot2TagMMap_t;

/* ---------------- Public API Implementation ----------------
* void memoryMap_multiboot2_init(const void* tag)
*	-Initialises memory map from a Multiboot2 memory map tag
*/

void memory_map_multiboot2_parse(const void* tag) {
	const Multiboot2TagMMap_t* mmap_tag = tag;

	if(mmap_tag->type != TAG_MMAP) {
		return;
	}

	const u8* end = (const u8*)mmap_tag + mmap_tag->size;
	const u8* entry_ptr = (const u8*)mmap_tag->entries;

	while (entry_ptr < end) {
		const x64MemoryRegion_t* entry = (const x64MemoryRegion_t*)entry_ptr;

    x64BootInfo_t* info = (x64BootInfo_t *)HAL->bootInfo;

    if (info->x64MemoryMapCount < MAX_MEMMAP_ENTRIES) {
      info->x64MemoryMap[info->x64MemoryMapCount++] = *entry;
    }

    size_t normalisedType = (entry->type == MEMORY_AVAILABLE) ? MEMORY_REGION_USABLE : MEMORY_REGION_RESERVED;

    if (info->base.memoryMapCount < MAX_MEMMAP_ENTRIES) {
      MemoryRegion_t normalisedEntry = (MemoryRegion_t){
        .baseAddr = (phys_addr_t)entry->addr,
        .regionLen = (size_t)entry->len,
        .type = normalisedType
      };

      info->base.memoryMap[info->base.memoryMapCount++] = normalisedEntry;
    }

		entry_ptr += mmap_tag->entrySize;
	}
}