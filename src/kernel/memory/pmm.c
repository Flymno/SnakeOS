#include <common/boot_info.h>
#include <common/types.h>
#include <hal/hal.h>
#include <common/memory_defs.h>
#include <lib/string.h>
#include <memory/pmm.h>

#define PAGE_ALIGN_DOWN(addr) ((addr) & ~((uintptr_t)(PAGE_SIZE) - 1))
#define PAGE_ALIGN_UP(addr)   (((addr) + ((uintptr_t)(PAGE_SIZE) - 1)) & ~((uintptr_t)(PAGE_SIZE) - 1))

#define ZONE_DMA_LIMIT ((phys_addr_t)0x1000000ULL)
#define ZONE_DMA32_LIMIT ((phys_addr_t)0x100000000ULL)

#define MAX_PMM_ZONES 64

typedef struct PMMZone
{
    phys_addr_t baseAddr;
    size_t pageCount;
    size_t freePages;
    size_t searchHint;
    u32 flags;
    u64* bitmap;
} PMMZone_t;

static PMMZone_t zone[MAX_PMM_ZONES];
static size_t zoneCount;

static status_t reserve_region(phys_addr_t base, size_t pageCount) {
    if (pageCount == 0) return SUCCESS;
    
    PMMZone_t* z;

    phys_addr_t reqStart = PAGE_ALIGN_DOWN(base);
    phys_addr_t reqEnd = reqStart + ((phys_addr_t)pageCount * PAGE_SIZE);

    bool matched = false;

    for (size_t i = 0; i < zoneCount; i++) {
        z = &zone[i];
        phys_addr_t zoneStart = z->baseAddr;
        phys_addr_t zoneEnd = z->baseAddr + ((phys_addr_t)z->pageCount * PAGE_SIZE);

        if (reqStart >= zoneEnd || reqEnd <= zoneStart) {
            continue;
        }

        matched = true;

        phys_addr_t overlapStart = (reqStart > zoneStart) ? reqStart : zoneStart;
        phys_addr_t overlapEnd   = (reqEnd < zoneEnd) ? reqEnd : zoneEnd;

        size_t firstPage = (size_t)((overlapStart - zoneStart) / PAGE_SIZE);
        size_t lastPage  = (size_t)((overlapEnd - zoneStart) / PAGE_SIZE);

        for (size_t p = firstPage; p < lastPage; p++) {
            size_t wordIndex = p / 64;
            u64 mask = 1ULL << (p % 64);

            if ((z->bitmap[wordIndex] & mask) == 0) {
                z->bitmap[wordIndex] |= mask;
                z->freePages--;
            }
        }
    }

    return matched ? SUCCESS : ERR_INVALID_ARG;
}

static void add_zone(BootInfo_t* info, phys_addr_t start, phys_addr_t end, u32 flags) {
    if (end <= start || zoneCount >= MAX_PMM_ZONES) return;
        
    size_t pageCount = (size_t)((end - start) / PAGE_SIZE);
    size_t bitmapBytes = PAGE_ALIGN_UP((pageCount + 7) / 8);

    phys_addr_t candidate = start;
    bool found = false;

    while (bitmapBytes <= end && candidate <= end - bitmapBytes)
    {
        bool conflict = false;

        for (size_t r = 0; r < info->reservedCount; r++) {
            phys_addr_t resStart = PAGE_ALIGN_DOWN(info->reserved[r].baseAddr);
            phys_addr_t resEnd = PAGE_ALIGN_UP(info->reserved[r].baseAddr + info->reserved[r].reservedLen);

            if (candidate < resEnd && candidate + bitmapBytes > resStart) {
                candidate = resEnd;
                conflict = true;
                break;
            }
        }

        if (!conflict) {
            found = true;
            break;
        }
    }
    
    if (!found) return;

    u64* bitmap = (u64 *)p2v(candidate);
    memset(bitmap, 0x0, bitmapBytes);

    size_t totalBits = bitmapBytes * 8;
    for (size_t bit = pageCount; bit < totalBits; bit++) {
        bitmap[bit / 64] |= (1ULL << (bit % 64));
    }

    PMMZone_t newZone = (PMMZone_t){
        .baseAddr = start,
        .pageCount = pageCount,
        .freePages = pageCount,
        .searchHint = 0,
        .flags = flags,
        .bitmap = bitmap
    };

    zone[zoneCount++] = newZone;

    reserve_region(candidate, (size_t)(bitmapBytes / PAGE_SIZE));
}

void pmm_init() {
    BootInfo_t* info = (BootInfo_t *)HAL->bootInfo;
    zoneCount = 0;

    for (size_t i = 0; i < info->memoryMapCount; i++) {
        if (zoneCount >= MAX_PMM_ZONES) break;

        MemoryRegion_t* region = &info->memoryMap[i];
        if (region->type != MEMORY_REGION_USABLE) continue;

        phys_addr_t start = PAGE_ALIGN_UP(region->baseAddr);
        phys_addr_t end = PAGE_ALIGN_DOWN(region->baseAddr + region->regionLen);
        if (end <= start) continue;
        
        if (start < ZONE_DMA_LIMIT) {
            phys_addr_t sliceEnd = (end < ZONE_DMA_LIMIT) ? end : ZONE_DMA_LIMIT;
            add_zone(info, start, sliceEnd, MEM_ZONE_DMA);
            start = sliceEnd;
        }

        if (start < end && start < ZONE_DMA32_LIMIT) {
            phys_addr_t sliceEnd = (end < ZONE_DMA32_LIMIT) ? end : ZONE_DMA32_LIMIT;
            add_zone(info, start, sliceEnd, MEM_ZONE_DMA32);
            start = sliceEnd;
        }

        if (start < end) {
            add_zone(info, start, end, 0);
        }
    }

    for (size_t r = 0; r < info->reservedCount; r++)
    {
        phys_addr_t resStart = PAGE_ALIGN_DOWN(info->reserved[r].baseAddr);
        phys_addr_t resEnd   = PAGE_ALIGN_UP(info->reserved[r].baseAddr + info->reserved[r].reservedLen);
        size_t resPages      = (size_t)((resEnd - resStart) / PAGE_SIZE);

        reserve_region(resStart, resPages);
    }
}

static phys_addr_t alloc_from_zone_type(size_t pageCount, u32 targetZone) {
    for (size_t i = 0; i < zoneCount; i++) {
        PMMZone_t* z = &zone[i];
        if (z->flags != targetZone || z->freePages < pageCount) continue;

        size_t totalWords = (z->pageCount + 63) / 64;
        size_t startWord = (z->searchHint < totalWords) ? z->searchHint : 0;

        if (pageCount == 1) {
            size_t w = startWord;
            while (w < (z->pageCount + 63) / 64)
            {
                if (z->bitmap[w] == ~0ULL) {
                    w++;
                    continue;
                }
                size_t bit = (size_t)__builtin_ctzll(~z->bitmap[w]);
                size_t pageIndex = (w * 64) + bit;

                z->bitmap[w] |= (1ULL << bit);
                z->freePages--;
                
                size_t nextHint = (pageIndex + 1) / 64;

                if (nextHint < totalWords) {
                    z->searchHint = nextHint;
                } else {
                    z->searchHint = 0;
                }

                return z->baseAddr + ((phys_addr_t)pageIndex * PAGE_SIZE);
            }
        } else {
            size_t runStart = 0;
            size_t runLen = 0;

            for (size_t p = startWord * 64; p < z->pageCount; p++)
            {
                if ((p % 64) == 0 && z->bitmap[p / 64] == ~0ULL) {
                    runLen = 0;
                    if (p + 64 + pageCount > z->pageCount) break;
                    p += 63;
                    continue;
                }

                if ((z->bitmap[p / 64] & (1ULL << (p % 64))) == 0) {
                    if (runLen == 0) runStart = p;
                    runLen++;

                    if (runLen == pageCount) {
                        for (size_t k = runStart; k < runStart + runLen; k++)
                        {
                            z->bitmap[k / 64] |= 1ULL << (k % 64);
                            z->freePages--;
                        }
                        
                        return z->baseAddr + ((phys_addr_t)runStart * PAGE_SIZE);
                    }
                } else {
                    runLen = 0;
                    if (p + 1 + pageCount > z->pageCount) break;
                } 
            }   
        }
    }
    return (phys_addr_t)0;
}

phys_addr_t pmm_alloc(size_t pageCount, u32 flags) {
    if (pageCount == 0) return (phys_addr_t)0;

    u32 zoneFlag = flags & MEM_ZONE_MASK;

    switch (zoneFlag)
    {
        case MEM_ZONE_NORMAL: {
            phys_addr_t addr = alloc_from_zone_type(pageCount, MEM_ZONE_NORMAL);
            if (addr == 0) addr = alloc_from_zone_type(pageCount, MEM_ZONE_DMA32);
            if (addr == 0) addr = alloc_from_zone_type(pageCount, MEM_ZONE_DMA);
            return addr;
        }
        
        case MEM_ZONE_DMA32: {
            phys_addr_t addr = alloc_from_zone_type(pageCount, MEM_ZONE_DMA32);
            if (addr == 0) addr = alloc_from_zone_type(pageCount, MEM_ZONE_DMA);
            return addr;
        }

        case MEM_ZONE_DMA: {
            phys_addr_t addr = alloc_from_zone_type(pageCount, MEM_ZONE_DMA);
            return addr;
        }

        default:
            return (phys_addr_t)0;
    }
}

status_t pmm_free(phys_addr_t addr, size_t pageCount) {
    if (pageCount == 0) return SUCCESS;

    addr = PAGE_ALIGN_DOWN(addr);

    for (size_t i = 0; i < zoneCount; i++) {
        PMMZone_t* z = &zone[i];

        if (addr >= z->baseAddr && (addr + pageCount * PAGE_SIZE) <= (z->baseAddr + z->pageCount * PAGE_SIZE)) {
            size_t firstPage = (size_t)((addr - z->baseAddr) / PAGE_SIZE);
            size_t lastPage = (size_t)(((addr + pageCount * PAGE_SIZE) - z->baseAddr) / PAGE_SIZE);

            if (firstPage / 64 < z->searchHint) {
                z->searchHint = firstPage / 64;
            }

            for (size_t p = firstPage; p < lastPage; p++) {
                if ((z->bitmap[p / 64] & (1ULL << (p % 64)))) {
                    z->bitmap[p / 64] &= ~(1ULL << (p % 64));
                    z->freePages++;
                }
            }
        return SUCCESS;
        }
    }
    return ERR_GENERIC;
}