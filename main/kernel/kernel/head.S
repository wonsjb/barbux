/* $Id: head.S,v 1.5 2006/09/17 22:46:51 barbux Exp $ */

#define ASM 1
#include <multiboot.h>

.text
.globl stext,idt,gdt_barbux_real


stext:
    jmp _stext

multiboot_eax:
.long 0
multiboot_ebx:
.long 0

/* Align 32 bits boundary. */
.align 4
/* Multiboot header. */
multiboot_header:
/* magic */
.long MULTIBOOT_HEADER_MAGIC
/* flags */
.long MULTIBOOT_HEADER_FLAGS
/* checksum */
.long -(MULTIBOOT_HEADER_MAGIC + MULTIBOOT_HEADER_FLAGS)



_stext:

    movl %eax, multiboot_eax
    movl %ebx, multiboot_ebx

    /* Bootstrap has already setup'ed this */
    #ifndef MM_NG

    call configure_pic

    call empty_8042

    movb    $0xD1,%al                     # command write
    outb    %al,$0x64
    call    empty_8042

    movb    $0xDF,%al                     # A20 on
    outb    %al,$0x60
    call    empty_8042

    cld
    cli

    call reload_gdt        # reload gdt so that we can overwrite the old one

    .byte 0xea    # change cs
    .long newcs
    .word 0x10
newcs:

    mov $0x18,%eax       # Mise en place des segments donnee et pile
    mov %ax,%ds        #
    mov %ax,%es        #
    mov %ax,%fs        #
    mov %ax,%gs        #
    mov %ax,%ss        #


    mov $stack_end,%eax   # Mise en place de la pile kernel
    mov %eax,%esp    #
    mov %eax,%ebp    #

    call init_bss    # initialize the bss

    xorl %eax,%eax      # test de la porte A20
1:  incl %eax        #
    movl %eax,0x000000    #
    cmpl %eax,0x100000    #
    je 1b         #

    call setupaging     # mise en place de la pagination

    #else

    /* Just reload stack */
    movl $0xc0050000, %eax
    movl %eax, %esp
    movl %eax, %ebp

    #endif

    call gere_idt    # mise en place d une idt
    lidt idt_descr    #


    movl (multiboot_ebx),%eax
    pushl %eax
    movl (multiboot_eax),%eax
    pushl %eax
    call kernelc        # appel du kernel propement dit
    call kernel_panic    # si on quitte le kernel on cause une Kernel Panic

fin:            # boucle infinie si on sort du kernel panic
    jmp fin        #


#ifndef MM_NG
setupaging:
    movl (multiboot_ebx),%eax
    pushl %eax
    call Pagination    # mise en place de la pagination
    popl %eax
    movl $barbux_pg_dir_addr,%eax
    movl %eax,%cr3
    movl %cr0,%eax
    orl $0x80000000,%eax
    movl %eax,%cr0

    ret
#endif

configure_pic:

    xor %eax, %eax    #; Paranoia
    xor %ebx, %ebx
    xor %ecx, %ecx
    xor %edx, %edx
    xor %esi, %esi
    xor %edi, %edi

    cli

    // reprogrammation des interruption
    mov     $0x11,%al               #;  initialization sequence
    out     %al,$0x20               #;  send it to 8259A-1
    call    delay
    out     %al,$0xA0                #; and to 8259A-2
    call    delay
    mov     $0x20,%al                #; start of hardware int's (0x20)
    out     %al,$0x21
    call    delay
    mov     $0x28,%al                #; start of hardware int's 2 (0x28)
    out     %al,$0xA1
    call    delay
    mov     $0x04,%al                #; 8259-1 is master
    out     %al,$0x21
    call    delay
    mov     $0x02,%al                #; 8259-2 is slave
    out     %al,$0xA1
    call    delay
    mov     $0x01,%al                #; 8086 mode for both
    out     %al,$0x21
    call    delay
    out     %al,$0xA1
    call    delay

    mov $0xff,%al            #; Interdit toute interruption
    out %al,$0xa1
    call delay

    mov $0xff,%al
    out %al,$0x21

    call delay

    ret

empty_8042:
    push    %ecx
    movl    $100000,%ecx

empty_8042_loop:
    dec     %ecx
    jz      empty_8042_end_loop

    call    delay

    inb     $0x64,%al                     # 8042 status port
    testb   $1,%al                        # output buffer?
    jz      no_output

    call    delay
    inb     $0x60,%al                     # read it
    jmp     empty_8042_loop

no_output:
    testb   $2,%al                        # is input buffer full?
    jnz     empty_8042_loop               # yes - loop

empty_8042_end_loop:
    pop    %ecx
    ret


delay:
    out %al,$0x80
    ret

gere_idt:
    lea ignore_int,%edx
    movl $(0x10 << 16),%eax
    movw %dx,%ax            /* selector = 0x0010 = cs */
    movw $0x8E00,%dx        /* interrupt gate - dpl=0, present */

    lea idt,%edi
    mov $256,%ecx
rp_sidt:
    movl %eax,(%edi)
    movl %edx,4(%edi)
    addl $8,%edi
    dec %ecx
    jne rp_sidt
    ret

int_msg:
    .asciz "Unknown interrupt\n"
    .word 0


.align 2
ignore_int:
    mov $0x20,%al
    outb %al,$0x20
    iret
    cld
    pushl %eax
    pushl %ecx
    pushl %edx
    push %ds
    push %es
    push %fs
    movl $0x18,%eax
    mov %ax,%ds
    mov %ax,%es
    mov %ax,%fs
    mov $barbux_pg_dir_addr,%eax
    mov %eax,%cr3
    pushl $int_msg
    call printk
mlop: jmp mlop
    popl %eax
    pop %fs
    pop %es
    pop %ds
    popl %edx
    popl %ecx
    popl %eax
    iret



// The interrupt descriptor table has room for 256 idt's

.align 4
.word 0
idt_descr:
    .word 256*8-1           # idt contains 256 entries
    .long idt

.align 4
idt:
    .fill 256,8,0           # idt is uninitialized
    .align 4
    .word 0

.align 2

reload_gdt:
    lgdt gdt_barbux
    ret

gdt_barbux:
.word 0x0400
.long gdt_barbux_real

.align 512
gdt_barbux_real:
.word 0,0,0,0
.word 0,0,0,0
.word 0xffff,0,0x9a00,0x00cf    # 0x10 kernel 4GB code at 0x00000000
.word 0xffff,0,0x9200,0x00cf    # 0x18 kernel 4GB data at 0x00000000
.word 0xffff,0,0xfa00,0x00cf    # 0x23 user   4GB code at 0x00000000
.word 0xffff,0,0xf200,0x00cf    # 0x2b user   4GB data at 0x00000000
.word 0x0067,0,0x8901,0x0010    # 0x30 TSS Systeme
.word 0,0,0
tss_barbux:

