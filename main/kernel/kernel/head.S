/* $Id: head.S,v 1.10 2006/10/21 13:18:15 rmp91 Exp $ */

#define ASM 1
#include <multiboot.h>
#include <segments.h>
#include <idt.h>

.text
.globl _start,idtstore,gdt_barbux_real,early_int,early_trap

#ifndef BVM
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
#endif

_start:

    movl %eax, multiboot_eax
    movl %ebx, multiboot_ebx

#ifdef BVM
    call kernelc
    call panic

    # just to evade errors...
.align 4
idtstore:
    .fill 256,8,0           # idt is uninitialized
    .align 4
    .word 0

#else

    call pic_init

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
    .word KERNEL_CS
newcs:

    movl $KERNEL_DS,%eax       # Mise en place des segments donnee et pile
    mov %ax,%ds        #
    mov %ax,%es        #
    mov %ax,%fs        #
    mov %ax,%gs        #
    mov %ax,%ss        #


    mov $stack_end,%eax   # Mise en place de la pile kernel
    mov %eax,%esp    #
    xorl %ebp,%ebp   # End of frames (for backtraces)

    call init_bss    # initialize the bss

    xorl %eax,%eax      # test de la porte A20
1:  incl %eax        #
    movl %eax,0x000000    #
    cmpl %eax,0x100000    #
    je 1b         #

    call setupaging     # mise en place de la pagination

    call early_idt_setup
    lidt idt_descr    # Load the initial IDT to catch early interrupts

    movl (multiboot_ebx),%eax
    pushl %eax
    movl (multiboot_eax),%eax
    pushl %eax
    call kernelc        # appel du kernel propement dit
    call kernel_panic    # si on quitte le kernel on cause une Kernel Panic

fin:            # boucle infinie si on sort du kernel panic
    jmp fin        #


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

/*
 * early_idt_setup()
 *
 * Init the early IDT. Handler addresses are already computed,
 * just need to fill the missing bits.
 * Called without any context, we can screw the regs (except %ebp)
 */

early_idt_setup:
    movl $idtstore, %edi
    /* Setup fault handlers 0-14 */
    movl $0x8f00, %ebx		# Trap gate, present, 32 bits, DPL 0
    movl $KERNEL_CS, %edx
    shll $16, %edx		# Code selector
    movl $15, %ecx
    call early_idt_fill
    /* Skip vector 15 */
    addl $8, %edi
    /* Setup fault handlers 16-19 */
    movl $4, %ecx
    call early_idt_fill
    /* Skip handlers 20-31 */
    addl $96, %edi
    /* Setup hw int handlers 32-47 */
    movl $0x8e00, %ebx		# Int gate, present, 32 bits, DPL 0
    movl $16, %ecx
    call early_idt_fill
    ret


/* early_idt_fill()
 *
 * Fill %ecx idt descriptors starting from %edi,
 * with type %ebx and code selector %edx.
 * Use %eax a temporary reg
 */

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
    SAVE_ALL
    movl %esp,%eax
    pushl %eax
    call early_trap
1:
    jmp  1b 

.align 4
early_int_entry:
    SAVE_ALL
    movl %esp,%eax
    pushl %eax
    call early_int
1:
    jmp  1b 
    

/* Macros for early faults/ints handlers  */
#define EARLY_FAULT_CODE(vector)    \
early_handler_##vector:        \
    pushl $vector;             \
    jmp early_trap_entry;

#define EARLY_FAULT_NOCODE(vector)  \
early_handler_##vector:        \
    pushl $0;                  \
    pushl $vector;             \
    jmp early_trap_entry;

#define EARLY_INT(vector)  \
early_handler_##vector:        \
    pushl $0;                  \
    pushl $(vector - 32);      \
    jmp early_int_entry;


/* Incomplete descriptor entry, the missing bits will be added dynamically */
#define EARLY_HANDLER_DESC(vector)  \
    .long early_handler_##vector;   \
    .long early_handler_##vector;

/* The early faults/ints entries */
    EARLY_FAULT_NOCODE(0)
    EARLY_FAULT_NOCODE(1)
    EARLY_FAULT_NOCODE(2)
    EARLY_FAULT_NOCODE(3)
    EARLY_FAULT_NOCODE(4)
    EARLY_FAULT_NOCODE(5)
    EARLY_FAULT_NOCODE(6)
    EARLY_FAULT_NOCODE(7)
    EARLY_FAULT_CODE(8)
    EARLY_FAULT_NOCODE(9)
    EARLY_FAULT_CODE(10)
    EARLY_FAULT_CODE(11)
    EARLY_FAULT_CODE(12)
    EARLY_FAULT_CODE(13)
    EARLY_FAULT_CODE(14)
    /* Fault 15 is reserved on x86 */
    EARLY_FAULT_NOCODE(16)
    EARLY_FAULT_CODE(17)
    EARLY_FAULT_NOCODE(18)
    EARLY_FAULT_NOCODE(19)
    /* Faults 20-31 are reserved on x86 */
    EARLY_INT(32)
    EARLY_INT(33)
    EARLY_INT(34)
    EARLY_INT(35)
    EARLY_INT(36)
    EARLY_INT(37)
    EARLY_INT(38)
    EARLY_INT(39) 
    EARLY_INT(40)
    EARLY_INT(41)
    EARLY_INT(42)
    EARLY_INT(43)
    EARLY_INT(44)
    EARLY_INT(45)
    EARLY_INT(46)
    EARLY_INT(47)


// The interrupt descriptor table has room for 256 idt's

.align 4
.word 0
idt_descr:
    .word 256*8-1           # idt contains 256 entries
    .long idtstore

.align 8
idtstore:
    /* Vectors 0-31: x86 traps */
    EARLY_HANDLER_DESC(0)
    EARLY_HANDLER_DESC(1)
    EARLY_HANDLER_DESC(2)
    EARLY_HANDLER_DESC(3)
    EARLY_HANDLER_DESC(4)
    EARLY_HANDLER_DESC(5)
    EARLY_HANDLER_DESC(6)
    EARLY_HANDLER_DESC(7)
    EARLY_HANDLER_DESC(8)
    EARLY_HANDLER_DESC(9)
    EARLY_HANDLER_DESC(10)
    EARLY_HANDLER_DESC(11)
    EARLY_HANDLER_DESC(12)
    EARLY_HANDLER_DESC(13)
    EARLY_HANDLER_DESC(14)
    /* Fault 15 is reserved on x86 */
    .quad 0
    EARLY_HANDLER_DESC(16)
    EARLY_HANDLER_DESC(17)
    EARLY_HANDLER_DESC(18)
    EARLY_HANDLER_DESC(19)
    /* Faults 20-31 are reserved on x86 */
    .fill 12,8,0
    /* Vectors 32-47: PC hw ints */
    EARLY_HANDLER_DESC(32)
    EARLY_HANDLER_DESC(33)
    EARLY_HANDLER_DESC(34)
    EARLY_HANDLER_DESC(35)
    EARLY_HANDLER_DESC(36)
    EARLY_HANDLER_DESC(37)
    EARLY_HANDLER_DESC(38)
    EARLY_HANDLER_DESC(39) 
    EARLY_HANDLER_DESC(40)
    EARLY_HANDLER_DESC(41)
    EARLY_HANDLER_DESC(42)
    EARLY_HANDLER_DESC(43)
    EARLY_HANDLER_DESC(44)
    EARLY_HANDLER_DESC(45)
    EARLY_HANDLER_DESC(46)
    EARLY_HANDLER_DESC(47)
    /* Vectors 48-255: undefined */
    .fill 208,8,0           # idt is uninitialized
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

#endif

multiboot_eax:
.long 0
multiboot_ebx:
.long 0

