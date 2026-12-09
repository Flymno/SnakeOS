[BITS 32]

global init_early_paging
global init_early_gdt

extern long_mode

PAGE_PRESENT equ 1 << 0
PAGE_WRITABLE equ 1 << 1
PAGE_HUGE equ 1 << 7

section .bootstrap.bss nobits noexec write alloc
align 4096

earlyPML4: resq 512
earlyPDPMirror: resq 512
earlyPDPHigh: resq 512
earlyPDKernel: resq 512

earlyGDT: resq 3

section .bootstrap.data noexec write alloc
align 8

earlyGdtStart:
    dq 0                         ; Null descriptor
    dq 0x00209A0000000000        ; Kernel Code (L-bit set, Present, Ring 0)
    dq 0x0000920000000000        ; Kernel Data (Present, Ring 0, Writable)
earlyGdtEnd:

earlyGdtPtr:
    dw earlyGdtEnd - earlyGdtStart - 1   ; Size (Limit)
    dd earlyGdtStart

section .bootstrap.text exec nowrite alloc

init_early_paging:
    cld

    mov edi, earlyPML4            ;Clear earlyPML4
    xor eax, eax
    mov ecx, 4096
    rep stosd

    xor esi, esi
.populateMirror:
    cmp esi, 512
    jge .populatedMirror

    mov eax, esi
    shl eax, 30
    or eax, PAGE_HUGE | PAGE_PRESENT | PAGE_WRITABLE

    mov edx, esi
    shr edx, 2

    mov [earlyPDPMirror + esi * 8], eax
    mov [earlyPDPMirror + esi * 8 + 4], edx

    inc esi
    jmp .populateMirror

.populatedMirror:
    xor esi, esi
.populateKernel:
    cmp esi, 4
    jge .populatedKernel

    mov eax, esi
    shl eax, 21
    add eax, 0x200000
    or eax, PAGE_HUGE | PAGE_PRESENT | PAGE_WRITABLE

    mov [earlyPDKernel + esi * 8], eax

    inc esi
    jmp .populateKernel

.populatedKernel:
    mov eax, earlyPDPMirror
    or eax, PAGE_PRESENT | PAGE_WRITABLE
    mov [earlyPML4], eax
    mov [earlyPML4 + 256 * 8], eax

    mov eax, earlyPDPHigh
    or eax, PAGE_PRESENT | PAGE_WRITABLE
    mov [earlyPML4 + 511 * 8], eax

    mov eax, earlyPDKernel
    or eax, PAGE_PRESENT | PAGE_WRITABLE
    mov [earlyPDPHigh + 510 * 8], eax
    mov eax, earlyPML4
    ret

init_early_gdt:
    lgdt [earlyGdtPtr]

	mov ax, 0x10             ;Reload segment registers
	mov ds, ax               ;Reload DS
    mov es, ax               ;Reload ES
    mov fs, ax               ;Reload FS
    mov gs, ax               ;Reload GS
    mov ss, ax               ;Reload SS

    jmp 0x08:long_mode       ;Jump into long mode