#ifndef HAL_PAGE_PROVIDER_H_
#define HAL_PAGE_PROVIDER_H_

#include <common/types.h>

#define PAGE_OP_ALLOC 0
#define PAGE_OP_FREE 1

typedef struct PageProviderReq
{
    u32 op;
    size_t pageCount;
    void* addr;
} PageProviderReq_t;


#endif