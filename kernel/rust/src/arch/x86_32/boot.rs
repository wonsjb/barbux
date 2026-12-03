use core::arch::global_asm;

global_asm!(
    r#"
    .section .multiboot, "a"
    .align 4
multiboot_header:
    .long 0x1BADB002
    .long 0x00000003
    .long -(0x1BADB002 + 0x00000003)

    .section .text.boot, "ax"
    .globl _start, idtstore, gdt_barbux_real

_start:
    movl %eax, multiboot_eax
    movl %ebx, multiboot_ebx

    call pic_init
    call empty_8042

    movb $0xD1, %al
    outb %al, $0x64
    call empty_8042

    movb $0xDF, %al
    outb %al, $0x60
    call empty_8042

    cld
    cli

    call reload_gdt

    .byte 0xea
    .long newcs
    .word 0x10

newcs:
    movl $0x18, %eax
    movw %ax, %ds
    movw %ax, %es
    movw %ax, %fs
    movw %ax, %gs
    movw %ax, %ss

    movl $stack_end, %eax
    movl %eax, %esp
    xorl %ebp, %ebp

    call init_bss

    xorl %eax, %eax
1:  incl %eax
    movl %eax, 0x000000
    cmpl %eax, 0x100000
    je 1b

    call setupaging

    call early_idt_setup
    lidtl idt_descr

    movl (multiboot_ebx), %eax
    pushl %eax
    movl (multiboot_eax), %eax
    pushl %eax
    call setup_i386
    addl $8, %esp
    call main
    call kernel_panic

fin:
    jmp fin

setupaging:
    movl (multiboot_ebx), %eax
    pushl %eax
    call Pagination
    popl %eax
    movl $barbux_pg_dir_addr, %eax
    movl %eax, %cr3
    movl %cr0, %eax
    orl $0x80000000, %eax
    movl %eax, %cr0
    ret

empty_8042:
    pushl %ecx
    movl $100000, %ecx

empty_8042_loop:
    decl %ecx
    jz empty_8042_end_loop

    call delay

    inb $0x64, %al
    testb $1, %al
    jz no_output

    call delay
    inb $0x60, %al
    jmp empty_8042_loop

no_output:
    testb $2, %al
    jnz empty_8042_loop

empty_8042_end_loop:
    popl %ecx
    ret

delay:
    outb %al, $0x80
    ret

early_idt_setup:
    movl $idtstore, %edi
    movl $0x8f00, %ebx
    movl $0x10, %edx
    shll $16, %edx
    movl $15, %ecx
    call early_idt_fill
    addl $8, %edi
    movl $4, %ecx
    call early_idt_fill
    ret

early_idt_fill:
    movl (%edi), %eax
    andl $0x0000ffff, %eax
    orl %edx, %eax
    stosl
    movl (%edi), %eax
    andl $0xffff0000, %eax
    orl %ebx, %eax
    stosl
    decl %ecx
    jne early_idt_fill
    ret

    .align 4
early_trap_entry:
    pushl %eax
    movl %gs, %eax
    pushl %eax
    movl %fs, %eax
    pushl %eax
    movl %es, %eax
    pushl %eax
    movl %ds, %eax
    pushl %eax
    pushl %ebp
    pushl %edi
    pushl %esi
    pushl %edx
    pushl %ecx
    pushl %ebx
    movl %esp, %eax
    pushl %eax
    call early_trap
1:
    jmp 1b

    .macro EARLY_FAULT_CODE vec
early_handler_\vec:
    pushl $\vec
    jmp early_trap_entry
    .endm

    .macro EARLY_FAULT_NOCODE vec
early_handler_\vec:
    pushl $0
    pushl $\vec
    jmp early_trap_entry
    .endm

    .macro EARLY_HANDLER_DESC vec
    .long early_handler_\vec
    .long early_handler_\vec
    .endm

    EARLY_FAULT_NOCODE 0
    EARLY_FAULT_NOCODE 1
    EARLY_FAULT_NOCODE 2
    EARLY_FAULT_NOCODE 3
    EARLY_FAULT_NOCODE 4
    EARLY_FAULT_NOCODE 5
    EARLY_FAULT_NOCODE 6
    EARLY_FAULT_NOCODE 7
    EARLY_FAULT_CODE   8
    EARLY_FAULT_NOCODE 9
    EARLY_FAULT_CODE   10
    EARLY_FAULT_CODE   11
    EARLY_FAULT_CODE   12
    EARLY_FAULT_CODE   13
    EARLY_FAULT_CODE   14
    EARLY_FAULT_NOCODE 16
    EARLY_FAULT_CODE   17
    EARLY_FAULT_NOCODE 18
    EARLY_FAULT_NOCODE 19

    .align 4
    .word 0
idt_descr:
    .word 256 * 8 - 1
    .long idtstore

    .align 8
idtstore:
    EARLY_HANDLER_DESC 0
    EARLY_HANDLER_DESC 1
    EARLY_HANDLER_DESC 2
    EARLY_HANDLER_DESC 3
    EARLY_HANDLER_DESC 4
    EARLY_HANDLER_DESC 5
    EARLY_HANDLER_DESC 6
    EARLY_HANDLER_DESC 7
    EARLY_HANDLER_DESC 8
    EARLY_HANDLER_DESC 9
    EARLY_HANDLER_DESC 10
    EARLY_HANDLER_DESC 11
    EARLY_HANDLER_DESC 12
    EARLY_HANDLER_DESC 13
    EARLY_HANDLER_DESC 14
    .quad 0
    EARLY_HANDLER_DESC 16
    EARLY_HANDLER_DESC 17
    EARLY_HANDLER_DESC 18
    EARLY_HANDLER_DESC 19
    .fill 12, 8, 0
    .fill 16, 8, 0
    .fill 208, 8, 0
    .align 4
    .word 0

    .align 2
reload_gdt:
    lgdtl gdt_barbux
    ret

gdt_barbux:
    .word 0x0400
    .long gdt_barbux_real

    .align 512
gdt_barbux_real:
    .word 0, 0, 0, 0
    .word 0, 0, 0, 0
    .word 0xffff, 0, 0x9a00, 0x00cf
    .word 0xffff, 0, 0x9200, 0x00cf
    .word 0xffff, 0, 0xfa00, 0x00cf
    .word 0xffff, 0, 0xf200, 0x00cf
    .word 0x0067, 0, 0x8901, 0x0010
    .word 0, 0, 0
tss_barbux:

multiboot_eax:
    .long 0
multiboot_ebx:
    .long 0
    "#,
    options(att_syntax)
);
