#include <common/types.h>
#include <hal/hal.h>
#include <hal/page_provider.h>

void* page_alloc(size_t pageCount) {
    void* allocatedPage = NULL;

    PageProviderReq_t req = (PageProviderReq_t){
        .op = PAGE_OP_ALLOC,
        .pageCount = pageCount,
        .addr = NULL
    };

    if (IS_ERR(HAL->active_page_provider->control(CMD_CTRL, (hal_arg_t)&req, (hal_arg_t)&allocatedPage))){
        return NULL;
    }

    return allocatedPage;
}

void page_free(void* addr, size_t pageCount) {
    PageProviderReq_t req = (PageProviderReq_t){
        .op = PAGE_OP_FREE,
        .pageCount = pageCount,
        .addr = addr
    };

    HAL->active_page_provider->control(CMD_CTRL, (hal_arg_t)&req, (hal_arg_t)0);
}