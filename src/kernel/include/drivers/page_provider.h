#ifndef DRIVERS_PAGE_PROVIDER_H_
#define DRIVERS_PAGE_PROVIDER_H_

#include <common/types.h>

void* page_alloc(size_t pageCount);
void page_free(void* addr, size_t pageCount);

#endif