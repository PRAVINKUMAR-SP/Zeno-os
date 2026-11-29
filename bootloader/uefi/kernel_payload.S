default rel
section .rdata align=16
global embedded_kernel_start
global embedded_kernel_end

embedded_kernel_start:
    incbin "build/kernel.elf"
embedded_kernel_end:
