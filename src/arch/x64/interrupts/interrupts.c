#include <common/types.h>
#include <arch/interrupts/interrupts.h>
#include <panic.h>
#include <drivers/cpu.h>
#include <lib/stdio.h>

static const char *exception_names[32] = {
    [EXCEPTION_DIVISION_ERROR] = "Division Error",
    [EXCEPTION_DEBUG] = "Debug",
    [EXCEPTION_NON_MASKABLE_INTERRUPT] = "Non-Maskable Interrupt",
    [EXCEPTION_BREAKPOINT] = "Breakpoint",
    [EXCEPTION_OVERFLOW] = "Overflow",
    [EXCEPTION_BOUND_RANGE_EXCEEDED] = "Bound Range Exceeded",
    [EXCEPTION_INVALID_OPCODE] = "Invalid Opcode",
    [EXCEPTION_DEVICE_NOT_AVAILABLE] = "Device Not Available",
    [EXCEPTION_DOUBLE_FAULT] = "Double Fault",
    [EXCEPTION_COPROCESSOR_SEGMENT_OVERRUN] = "Coprocessor Segment Overrun",
    [EXCEPTION_INVALID_TSS] = "Invalid TSS",
    [EXCEPTION_SEGMENT_NOT_PRESENT] = "Segment Not Present",
    [EXCEPTION_STACK_SEGMENT_FAULT] = "Stack-Segment Fault",
    [EXCEPTION_GENERAL_PROTECTION_FAULT] = "General Protection Fault",
    [EXCEPTION_PAGE_FAULT] = "Page Fault",
    [EXCEPTION_x87_FLOATING_POINT_EXCEPTION] = "x87 Floating-point Exception",
    [EXCEPTION_ALIGNMENT_CHECK] = "Alignment Check",
    [EXCEPTION_MACHINE_CHECK] = "Machine Check",
    [EXCEPTION_SIMD_FLOATING_POINT_EXCEPTION] = "SIMD Floating-point Exception",
    [EXCEPTION_VIRTUALISATION_EXCEPTION] = "Virtualisation Exception",
    [EXCEPTION_CONTROL_PROTECTION_EXCEPTION] = "Control Protection Exception",
    [EXCEPTION_HYPERVISOR_INJECTION_EXCEPTION] = "Hypervisor Injection Exception",
    [EXCEPTION_VMM_COMMUNICATION_EXCEPTION] = "VMM Communication Exception",
    [EXCEPTION_SECURITY_EXCEPTION] = "Security Exception"
};

typedef struct __attribute__((packed)) Registers {
    u64 r15, r14, r13, r12, r11, r10, r9, r8;
    u64 rbp, rdi, rsi, rdx, rcx, rbx, rax;

    u64 int_no;
    u64 err_code;

    u64 rip;
    u64 cs;
    u64 rflags;
    u64 rsp;
    u64 ss;
} Registers_t;

// temporary until icba to do long output in printf
static inline void print_u64(const char *label, u64 val) {
    printf("%s: %#08x%08x  ", label, (u32)(val >> 32), (u32)val);
}

static void exception_handler(Registers_t *regs) {
    cpu_irq_disable();
    const char *name = exception_names[regs->int_no];

    printf("\n================KERNEL PANIC================\n");
    printf("Exception %s (Vector: %d) | Error Code: %d \n", name, regs->int_no, regs->err_code);

    print_u64("RAX", regs->rax); print_u64("RBX", regs->rbx); print_u64("RCX", regs->rcx); printf("\n");
    print_u64("RDX", regs->rdx); print_u64("RSI", regs->rsi); print_u64("RDI", regs->rdi); printf("\n");
    print_u64("RBP", regs->rbp); print_u64("RSP", regs->rsp); print_u64("R8 ", regs->r8); printf("\n");
    print_u64("R9 ", regs->r9); print_u64("R10", regs->r10); print_u64("R11", regs->r11); printf("\n");
    print_u64("R12", regs->r12); print_u64("R13", regs->r13); print_u64("R14", regs->r14); printf("\n");
    print_u64("R15", regs->r15); print_u64("RIP", regs->rip); print_u64("FLG", regs->rflags); printf("\n");
    printf("CS: %#04x  SS: %#04x\n", (u32)regs->cs, (u32)regs->ss);

    kpanic_end((virt_addr_t *)regs->rbp);
}

void interrupt_handler(Registers_t *regs) {
    if (regs->int_no < 32) {
        exception_handler(regs);
    }
}