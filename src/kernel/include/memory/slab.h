#ifndef MEMORY_SLAB_H_
#define MEMORY_SLAB_H_

#include <common/types.h>
#include <hal/hal.h>

#define SLAB_MAGIC 0x534C4142

//forward declarations are necessary here
typedef struct Slot Slot_t;
typedef struct SlabPage SlabPage_t;

struct Slot {
    Slot_t* next;
};

struct SlabPage {
    HALDevice_t* provider;
    u32 checksum;
    SlabPage_t* next;
    Slot_t* freeList;
    size_t freeCount;
    size_t objSize;
};


void* slab_alloc(void** bucketHead, size_t objSize);
bool slab_free(void* obj);

#endif