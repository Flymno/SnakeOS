#include <hal/hal.h>
#include <hal/page_provider.h>
#include <memory/pmm.h>
#include <common/types.h>
#include <common/memory_defs.h>
#include <memory/drivers/pmm.h>
#include <memory/heap.h>
#include <lib/string.h>

static status_t control(u32 CMD, hal_arg_t in, hal_arg_t out) {
    switch (CMD)
    {
        case CMD_INIT: {
            return SUCCESS;
        }
        
        case CMD_CTRL: {
            if (!in) {
                return ERR_INVALID_ARG;
            }

            PageProviderReq_t *req = (PageProviderReq_t *)in;
            switch (req->op)
            {
                case PAGE_OP_NOP: {
                    return SUCCESS;
                }

                case PAGE_OP_ALLOC: {
                    req->addr = NULL;

                    if (!out || req->pageCount == 0) {
                        return ERR_INVALID_ARG;
                    }

                    void** outAddr = (void**)out;
                    *outAddr = NULL;

                    phys_addr_t phys = pmm_alloc(req->pageCount, MEM_ZONE_NORMAL);
                    if (phys == 0) {
                        return ERR_NO_MEM;
                    }
                    
                    *outAddr = (void*)p2v(phys);
                    return SUCCESS;
                }
                
                case PAGE_OP_FREE: {
                    if (!req->addr || req->pageCount == 0) {
                        return ERR_INVALID_ARG;
                    }

                    if (IS_OK(pmm_free(v2p((uintptr_t)req->addr), req->pageCount))) {
                        if (out) {
                            *(void**)out = NULL;
                        }
                        return SUCCESS;
                    } else {
                        return ERR_GENERIC;
                    }
                    
                }

                default:
                    return ERR_INVALID_ARG;
            }
        }
        case CMD_IDENT: {
            if (!out) {
                return ERR_INVALID_ARG;
            }

            CmdIdentResponse_t *ident = (CmdIdentResponse_t *)out;
            ident->dev_type = DEV_PAGE_PROVIDER;
            strcpy(ident->name, "Bitmap Physical Memory Manager");
            return SUCCESS;
        }

        default:
            return ERR_INVALID_ARG;
    }
}

HALDevice_t* pmm_hal_registration(void) {
    HALDevice_t *devInfo = kmalloc(sizeof(HALDevice_t));
    if (!devInfo) return NULL;
    devInfo->control = control;

    return devInfo;
}