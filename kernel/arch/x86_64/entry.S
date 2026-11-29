[bits 64]
global kernel_entry
global gdt_flush
extern kmain

section .text
kernel_entry:
    cli
    ; Bootloader compiles with MSVC ABI (--target=x86_64-pc-windows-msvc),
    ; so boot_info pointer is passed in RCX.
    ; System V AMD64 ABI expects 1st argument in RDI.
    mov rdi, rcx

    ; Enable x87 FPU and SSE/SSE2 instructions cleanly in hardware
    mov rax, cr0
    and ax, 0xFFFB      ; Clear EM (bit 2)
    or  ax, 0x0002      ; Set MP (bit 1)
    mov cr0, rax

    mov rax, cr4
    or  eax, (1 << 9) | (1 << 10) ; Set OSFXSR + OSXMMEXCPT
    mov cr4, rax
    fninit

    ; Set up 128 KB 64-bit kernel stack
    lea rsp, [rel kernel_stack_top]
    and rsp, -16

    ; Clear Direction Flag
    cld

    ; Call kernel main: void kmain(BootInfo* boot_info)
    call kmain

.hang:
    cli
    hlt
    jmp .hang

gdt_flush:
    lgdt [rdi]
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov fs, ax
    mov gs, ax
    push qword 0x08
    lea rax, [rel .reload_cs]
    push rax
    retfq
.reload_cs:
    ret

section .bss
align 16
kernel_stack:
    resb 131072 ; 128 KB kernel stack
kernel_stack_top:
