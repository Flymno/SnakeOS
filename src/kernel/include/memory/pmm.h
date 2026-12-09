#ifndef MEMORY_PMM_H_
#define MEMORY_PMM_H_

#include <common/types.h>

void pmm_init();
phys_addr_t pmm_alloc(size_t pageCount, u32 flags);
status_t pmm_free(phys_addr_t addr, size_t pageCount);

#endif