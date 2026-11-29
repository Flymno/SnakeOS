#include <common/types.h>
#include <arch/cpu/gdt.h>
#include <arch/cpu/tss.h>

#define ACCESS_PRESENT (1 << 7)
#define ACCESS_USER (3 << 5)
#define ACCESS_CODE_DATA (1 << 4)
#define ACCESS_CODE (1 << 3)
#define ACCESS_RW (1 << 1) 

#define ACCESS_TSS_64 0x09

#define FLAG_LONG (1 << 1)

void load_gdt(virt_addr_t gdtr);

typedef struct __attribute__((packed)) GDTR
{
    u16 limit;
    virt_addr_t base;
} GDTR_T;


typedef struct GDTSegmentDescriptor {
    u32 base;
    u32 limit;
    u8 flags;
    u8 accessByte;
} GDTSegmentDescriptor_t;

typedef struct GDTSystemSegmentDescriptor
{
    virt_addr_t base;
    u32 limit;
    u8 flags;
    u8 accessByte;
} GDTSystemSegmentDescriptor_t;

u64 GDT[7];

static u64 encode_segment(GDTSegmentDescriptor_t sourceDescriptor) {
    u64 encodedDescriptor = 0;
    u8 *bytes = (u8 *)&encodedDescriptor;

    bytes[0] = sourceDescriptor.limit & 0xFF;
    bytes[1] = (sourceDescriptor.limit >> 8) & 0xFF;
    bytes[6] = (sourceDescriptor.limit >> 16) & 0x0F;

    bytes[2] = sourceDescriptor.base & 0xFF;
    bytes[3] = (sourceDescriptor.base >> 8) & 0xFF;
    bytes[4] = (sourceDescriptor.base >> 16) & 0xFF;
    bytes[7] = (sourceDescriptor.base >> 24) & 0xFF;

    bytes[5] = sourceDescriptor.accessByte;

    bytes[6] |= (sourceDescriptor.flags & 0x0F) << 4;

    return encodedDescriptor;
}

static void encode_system_segment(GDTSystemSegmentDescriptor_t sourceDescriptor, u64 out[2]) {
    out[0] = encode_segment((GDTSegmentDescriptor_t){
        .base = (u32)(sourceDescriptor.base & 0xFFFFFFFF),
        .limit = sourceDescriptor.limit,
        .flags = sourceDescriptor.flags,
        .accessByte = sourceDescriptor.accessByte
    });
    out[1] = (sourceDescriptor.base >> 32) & 0xFFFFFFFF;
}

void gdt_init(void) {
    GDT[0] = 0;
    GDT[1] = encode_segment((GDTSegmentDescriptor_t){
        .base = 0,
        .limit = 0x000FFFFF,
        .accessByte = ACCESS_PRESENT | ACCESS_CODE_DATA | ACCESS_CODE | ACCESS_RW,
        .flags = FLAG_LONG
    });
    GDT[2] = encode_segment((GDTSegmentDescriptor_t){
        .base = 0,
        .limit = 0x000FFFFF,
        .accessByte = ACCESS_PRESENT | ACCESS_CODE_DATA | ACCESS_RW,
        .flags = 0
    });
    GDT[3] = encode_segment((GDTSegmentDescriptor_t){
        .base = 0,
        .limit = 0x000FFFFF,
        .accessByte = ACCESS_PRESENT | ACCESS_USER | ACCESS_CODE_DATA | ACCESS_RW,
        .flags = 0
    });
    GDT[4] = encode_segment((GDTSegmentDescriptor_t){
        .base = 0,
        .limit = 0x000FFFFF,
        .accessByte = ACCESS_PRESENT | ACCESS_USER | ACCESS_CODE_DATA | ACCESS_CODE | ACCESS_RW,
        .flags = FLAG_LONG
    });

    u64 tss[2];

    encode_system_segment((GDTSystemSegmentDescriptor_t){
        .base = (virt_addr_t)tss_get(),
        .limit = sizeof(TSS_T) - 1,
        .accessByte = ACCESS_PRESENT | ACCESS_TSS_64,
        .flags = 0
    }, tss);

    GDT[5] = tss[0];
    GDT[6] = tss[1];

    GDTR_T gdtr = (GDTR_T){
        .limit = (sizeof(GDT) - 1),
        .base = (virt_addr_t)&GDT
    };

    load_gdt((virt_addr_t)&gdtr);
}