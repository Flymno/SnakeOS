#include <common/types.h>
#include <common/memory_defs.h>
#include <memory/pmm.h>
#include <memory/slab.h>
#include <lib/stdio.h>
#include <hal/hal.h>

static u32 slab_get_checksum(SlabPage_t* slab) {
    return SLAB_MAGIC ^ ((uintptr_t)slab) ^ slab->objSize;
}

static void slab_init_new(SlabPage_t** slabList, size_t objSize) {
    void* rawMem;
    SlabPage_t* slab;

    if (objSize < sizeof(Slot_t)) objSize = sizeof(Slot_t);
    objSize = (objSize + 7) & ~7;

    if (!HAL->active_page_provider) {
        rawMem = (void*)palloc(1, PALLOC_LOWMEM);
        if (rawMem) {
            rawMem = (void*)p2v((uintptr_t)rawMem);
        } else {
            printf("\nPANIC! FATAL: Out of memory\n");
            return;
        }

        slab = (SlabPage_t *)rawMem;
        slab->provider = NULL;
    } else {
        HAL->active_page_provider->control(CMD_CTRL, (hal_arg_t)0, (hal_arg_t)&rawMem);
        if (!rawMem) {
            printf("\nPANIC! FATAL: Out of memory\n");
            return;
        }

        slab = (SlabPage_t *)rawMem;
        slab->provider = HAL->active_page_provider;
    }

    slab->next = NULL;
    slab->freeList = NULL;
    size_t maxObjects = (PAGE_SIZE - sizeof(SlabPage_t)) / objSize;
    slab-> freeCount = maxObjects;
    slab->objSize = objSize;

    slab->checksum = slab_get_checksum(slab);

    uintptr_t currentObj = (uintptr_t)slab + sizeof(SlabPage_t);
    
    for (size_t i = 0; i < maxObjects; i++) {
        Slot_t* currentSlot = (Slot_t*)currentObj;

        currentSlot->next = slab->freeList;
        slab->freeList = currentSlot;

        currentObj += objSize;
    }

    if (*slabList != NULL) {
        slab->next = *slabList;
    }
    *slabList = slab;
}

void* slab_alloc(void** bucketHead, size_t objSize) {
    SlabPage_t* search = (SlabPage_t*)*bucketHead;

    while (search != NULL && search->freeCount == 0) {
        search = search->next;
    }

    if (search == NULL) {
        slab_init_new((SlabPage_t**)bucketHead, objSize);
        search = (SlabPage_t*)*bucketHead;
    }

    Slot_t* currentSlot = search->freeList;
    search->freeList = currentSlot->next;
    search->freeCount--;

    return (void*)currentSlot;
}

bool slab_free(void* obj) {
    SlabPage_t* currentSlab = (SlabPage_t*)((uintptr_t)obj & ~(PAGE_SIZE - 1));

    u32 checksum = slab_get_checksum(currentSlab);
    if (checksum != currentSlab->checksum) return false;

    Slot_t* currentSlot = (Slot_t*)obj;
    currentSlot->next = currentSlab->freeList;
    currentSlab->freeList = currentSlot;
    currentSlab->freeCount++;

    return true;
}