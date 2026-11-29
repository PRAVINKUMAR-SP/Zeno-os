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

    ; Set up 64-bit kernel stack
    lea rsp, [rel kernel_stack_top]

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
    resb 65536 ; 64 KB kernel stack
kernel_stack_top:
