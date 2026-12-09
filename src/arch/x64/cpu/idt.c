#include <common/types.h>
#include <arch/cpu/gdt.h>
#include <arch/cpu/idt.h>

#define IDT_MAX_ENTRIES 256
#define IDT_ATTR_INTERRUPT_GATE 0x8E

typedef struct __attribute__((packed)) IDTR {
	u16	limit;
	virt_addr_t	base;
} IDTR_t;

typedef struct __attribute__((packed)) IDTDescriptor {
    virt_addr_t isr;
    u8 attributes;
    u8 ist;
} IDTDescriptor_t;

__attribute__((aligned(0x10))) static u64 IDT[IDT_MAX_ENTRIES][2];

extern void* isr_stub_table[IDT_MAX_ENTRIES];
extern void load_idt(virt_addr_t idtr);

static void encode_descriptor(IDTDescriptor_t entry, u64 out[2]) {
    out[0] = ((u64)(entry.isr) & 0xFFFF) 
            | ((u64)(GDT_KERNEL_CODE) << 16)
            | ((u64)(entry.ist & 0x7) << 32)
            | ((u64)(entry.attributes) << 40)
            | ((((u64)(entry.isr) >> 16) & 0xFFFF) << 48);

    out[1] = ((u64)(entry.isr) >> 32);
}

void idt_init(void) {
    
    for (u16 vector = 0; vector < IDT_MAX_ENTRIES; vector++) {
        u64 entry[2];
        IDTDescriptor_t descriptor = (IDTDescriptor_t) {
            .isr = (virt_addr_t)isr_stub_table[vector],
            .attributes = IDT_ATTR_INTERRUPT_GATE,
            .ist = 0,
        };

        encode_descriptor(descriptor, entry);

        IDT[vector][0] = entry[0];
        IDT[vector][1] = entry[1];
    }

    IDTR_t idtr = (IDTR_t){
        .limit = (uint16_t)sizeof(IDT) - 1,
        .base = (virt_addr_t)&IDT[0]
    };
    
    load_idt((virt_addr_t)&idtr);
}
