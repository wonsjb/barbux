/* $Id: entry.S,v 1.9 2006/10/01 16:31:46 barbux Exp $ */

/* Fichier d entree dans le kernel
 * C est par ici que le system repasse en mode systeme
 */

.text
.globl switch_task,system_call,switch_task_2, getebp

saveax:
.long 0
savebx:
.long 0
savecx:
.long 0
savecr3:
.long 0
savecr2:
.long 0
print:
.string "\nstack : %x %x %x %x %x %x %x %x %x %x %x %x %x %x %x %x %x %x %x %x %x %x %x %x %x %x %x %x %x %x %x %x %x %x %x\n"
.long 0

#define PUSHALL push %ds ;\
    push %es ;\
    push %fs ;\
    push %gs ;\
 \
    pushl %ebp ;\
;\
    pushl %eax ;\
    movl savecr3,%eax ;\
    pushl %eax ;\
    pushl %esi ;\
    pushl %edi ;\
    pushl %edx ;\
    pushl %ecx ;\
    pushl %ebx

#define PUSHALL2 push %ds ;\
    push %es ;\
    push %fs ;\
    push %gs ;\
 \
    pushl %ebp ;\
;\
    pushl %eax ;\
    movl %cr3,%eax ;\
    pushl %eax ;\
    pushl %esi ;\
    pushl %edi ;\
    pushl %edx ;\
    pushl %ecx ;\
    pushl %ebx



#define POPALL popl %ebx ;\
    popl %ecx ;\
    popl %edx ;\
    popl %edi ;\
    popl %esi ;\
    popl %eax ;\
    movl %eax,%cr3 ;\
;\
    popl %eax ;\
    popl %ebp ;\
    pop %gs ;\
    pop %fs ;\
    pop %es ;\
    pop %ds

#define KERSEG \
    pushl %eax ;\
    movw $0x18, %ax ;\
    movw %ax, %ds ;\
    movw %ax, %es ;\
    movw %ax, %fs ;\
    movw %ax, %gs ;\
    popl %eax

#define ENTRY_PRELUDE_HARD(number) \
.globl hard_entry_##number ;\
hard_entry_##number : \
    cli;

#define ENTRY_PRELUDE_SOFT(number) \
.globl soft_entry_##number ;\
soft_entry_##number: \
    cli;

#define ENTRY_FAULT(number) \
    movl %eax,saveax;\
    movl (%esp),%eax;\
    movl %eax,savebx;\
    movl %cr2,%eax;\
    movl %eax,savecr2;\
    movl 8(%esp),%eax;\
    cmpl %eax,0x10;\
    jne 1f;\
    push %ss;\
    push %esp;\
    jmp 2f;\
1: \
    movl 20(%esp),%eax;\
    pushl %eax;\
    movl 20(%esp),%eax;\
    pushl %eax;\
2: \
    movl 20(%esp),%eax;\
    pushl %eax;\
    movl 20(%esp),%eax;\
    pushl %eax;\
    movl 20(%esp),%eax;\
    pushl %eax;\
    movl saveax,%eax;\
    PUSHALL2;\
    pushl savebx;\
    pushl savecr2;\
    pushl $##number; \
    call irq_soft_dispatcher;\
    popl %eax;\
    popl %eax;\
    popl %eax;\
    jmp switch_task_4;

#define ENTRY_FAULT_ERROR(number) \
    ENTRY_PRELUDE_SOFT(number) \
    ENTRY_FAULT(number)

#define ENTRY_FAULT_ZERO(number) \
    ENTRY_PRELUDE_SOFT(number) \
    pushl $0; \
    ENTRY_FAULT(number)

#define ENTRY_HARD(number) \
    ENTRY_PRELUDE_HARD(number) \
    PUSHALL2;\
    KERSEG;\
    pushl $##number; \
    call irq_hard_dispatcher ;\
    popl %eax;\
    POPALL;\
    iret;


thebigtest:
    pushl %eax
    movl do_debug_stack, %eax
    cmpl $0, %eax
    jne thewrite
    popl %eax
    ret

thewrite:
    popl %eax
    popl %eax
    pushl $print
    call printk_r
fin:
    jmp fin


switch_task:                            // This is the timer entry
    cli
    incl jiffies                        // Increment jiffies

    pushl %eax                          // Save %eax on the stack
    movl %cr3,%eax                      // Save the current cr3
    movl %eax,savecr3                   // in the savecr3 variable
    movl $barbux_pg_dir_addr,%eax       // Switch to system cr3
    movl %eax,%cr3                      //

    movl $0,self_sleep                  // Indicate to the sheduler we come from the timer

    jmp switch_task_3                   // Goto next part

switch_task_2:                          // This the self sleep entry
    cli

    pushl %eax
    movl %cr3,%eax
    movl %eax,savecr3
    movl $barbux_pg_dir_addr,%eax
    movl %eax,%cr3

    movl $1,self_sleep                  // indicate we come from a self sleep

    jmp switch_task_3

switch_task_4:                          // Called after a fault management
                                        // The current processus will be probably be cleaned by the scheduler
    pushl %eax
    movl %cr3,%eax
    movl %eax,savecr3
    movl $barbux_pg_dir_addr,%eax
    movl %eax,%cr3

    movl $0,self_sleep

switch_task_3:

    movl $0, reschedule                 // Indicate we are not rescheduling

    movl current, %eax
    cmpl $0,%eax                        // test if current exist (not null)
    je suite
    movl (%eax),%eax                    // test current->kernel
    cmpl $0,%eax                        // 1 for kernel, 0 for user
    je suite                            // go to suite when user process

    popl %eax                           // restore %eax

    movl %eax,saveax                    // Save %eax
    movl %ebx,savebx                    // Save %ebx
    movl %ecx,savecx                    // Save %ecx

    movl %esp,%eax                      // Save current stack in %eax
    movl %ss,%ebx                       // save current ss in %ebx

    movl $pilesys,%ecx
    movl %ecx,%esp                      // Set the stack to systeme stack
    movl $0x18,%ecx
    movl %ecx,%ss                       // Set the stack segment to systeme one
    movl savecx ,%ecx                   // Restore %ecx

    pushl %ebx                          // Put the former stack segment on the system stack
    pushl %eax                          // Put the former stack pointer on the system stack
    movl 8(%eax),%ebx                   // Put former %esp + 8 on the system stack (%cs before interrupt)
    pushl %ebx
    movl 4(%eax),%ebx                   // Put former %esp + 4 on the system stack (%eip before interrupt)
    pushl %ebx
    movl (%eax),%ebx                    // Put former %esp + 0 on the system stack (error code)
    pushl %ebx

    movl saveax,%eax                    // restore %eax
    movl savebx,%ebx                    // restore %ebx


    PUSHALL                             // Push all register but %eip %cs %esp %ss
                                        // the cr3 pushed is the content of savecr3

    call do_switch_task                 // Call the scheduler (kernel thread)


    movl current, %eax
    movl (%eax),%ebx                    // test current->kernel
    cmpl $0,%ebx
    je suite12                          // jump to suite12 for user process

suite11:                                // Here we are jumping to a kernel thread

    POPALL                              // pop all register but %eip %cs %esp %ss
                                        // the stack should look like :
                                        // - %eip before interrupt         <- %esp
                                        // - %cs before interrupt           4(%esp)
                                        // - eflags before interrupt        8(%esp)
                                        // - former %esp                   12(%esp)
                                        // - former %ss                    16(%esp)
                                        // upper bound of system stack

    movl %ebx,savebx                    // Save %eax and %ebx
    movl %eax,saveax
    movl 12(%esp), %eax                 // move former %esp to %eax
    popl %ebx                           // put error code in %ebx
    movl %ebx,(%eax)                    // copy error code on top of the former stack
    popl %ebx
    movl %ebx,4(%eax)                   // copy %eip before interrupt on 4(former %esp)
    popl %ebx
    movl %ebx,8(%eax)                   // copy %cs before interrupt on 8(former %esp)
    popl %eax                           // put former %esp in %eax
    popl %ebx                           // put former %ss in %ebx
    movl %eax,%esp                      // restore former %esp
    movl %ebx,%ss                       // restore former %ss

    movl saveax,%eax                    // restore %eax and %ebx
    movl savebx,%ebx
                                        // At this point, the systeme stack is empty
                                        // the former stack looks like :
                                        // - %eip before interrupt         <- %esp
                                        // - %cs before interrupt           4(%esp)
                                        // - %eflags before interrupt       8(%esp)
                                        // ... lots of data for the thread ...

    iret                                // return to the kernel thread


suite:                                  // Here we are for process users
    popl %eax                           // restore %eax

    PUSHALL                             // Push all register but %eip %cs %esp %ss
                                        // the cr3 pushed is the content of savecr3

    KERSEG                              // put 0x18 (kernel data segment) for all data segments

    call do_switch_task                 // Call the scheduler (user process)


    movl current, %eax
    movl (%eax),%eax                    // Check for current->kernel
    cmpl $1,%eax
    je suite11                          // go to suite11 for kernel threads

suite12:

    POPALL                              // Here we are for a user process

    iret                                // control back to user process

fin_switch_task:


ENTRY_HARD(0);
ENTRY_HARD(1);
ENTRY_HARD(2);
ENTRY_HARD(3);
ENTRY_HARD(4);
ENTRY_HARD(5);
ENTRY_HARD(6);
ENTRY_HARD(7);
ENTRY_HARD(8);
ENTRY_HARD(9);
ENTRY_HARD(10);
ENTRY_HARD(11);
ENTRY_HARD(12);
ENTRY_HARD(13);
ENTRY_HARD(14);
ENTRY_HARD(15);
ENTRY_HARD(16);
ENTRY_HARD(17);
ENTRY_HARD(18);
ENTRY_HARD(19);
ENTRY_HARD(20);
ENTRY_HARD(21);
ENTRY_HARD(22);
ENTRY_HARD(23);
ENTRY_HARD(24);
ENTRY_HARD(25);
ENTRY_HARD(26);
ENTRY_HARD(27);
ENTRY_HARD(28);
ENTRY_HARD(29);
ENTRY_HARD(30);
ENTRY_HARD(31);

system_call:
    cli

    movl $0 , reschedule

    push %ds
    push %es
    push %fs
    push %gs

    pushl %ebp

    push %eax

    pushl %esi
    pushl %edi
    push %edx
    push %ecx
    push %ebx

    KERSEG

    shl $2,%eax
    addl $system_calls,%eax         //
    cmpl $system_calls,%eax         // check if the system call is valid
    jl 1f                           //
    cmpl $fin_system_calls,%eax     //
    jge 1f                          //
    movl (%eax),%eax
    call *%eax                      // Actually call the interrupt handler

2:

    popl %edi
    popl %edi
    popl %edi
    popl %edi

    popl %esi
    popl %ebp
    popl %ebp
    pop %gs
    pop %fs
    pop %es
    pop %ds

    cmp $1,reschedule    // If the system call caused the process to exit,
    je switch_task_4     // go to switch_task_4

    iret

1:
    movl $-10,%eax
    jmp 2b

ENTRY_FAULT_ZERO(0); // divide error
ENTRY_FAULT_ZERO(1); // debug -- not used
ENTRY_FAULT_ZERO(2); // NMI
ENTRY_FAULT_ZERO(3); // breakpoint
ENTRY_FAULT_ZERO(4); // overflow
ENTRY_FAULT_ZERO(5); // bound range exceeded
ENTRY_FAULT_ZERO(6); // invalid opcode
ENTRY_FAULT_ZERO(7); // device not available
ENTRY_FAULT_ERROR(8); // double fault
ENTRY_FAULT_ZERO(9); // coprocessor segment overrun -- deprecated
ENTRY_FAULT_ERROR(10); // invalid TSS
ENTRY_FAULT_ERROR(11); // segment not present
ENTRY_FAULT_ERROR(12); // stack fault
ENTRY_FAULT_ERROR(13); // general protection error
ENTRY_FAULT_ERROR(14); // page fault
ENTRY_FAULT_ZERO(15); // unused
ENTRY_FAULT_ZERO(16); // x86 FPU floating point error
ENTRY_FAULT_ERROR(17); // alignment check
ENTRY_FAULT_ZERO(18); // machine ckeck
ENTRY_FAULT_ZERO(19); // SIMD floating point exception
ENTRY_FAULT_ZERO(20); // unused
ENTRY_FAULT_ZERO(21); // unused
ENTRY_FAULT_ZERO(22); // unused
ENTRY_FAULT_ZERO(23); // unused
ENTRY_FAULT_ZERO(24); // unused
ENTRY_FAULT_ZERO(25); // unused
ENTRY_FAULT_ZERO(26); // unused
ENTRY_FAULT_ZERO(27); // unused
ENTRY_FAULT_ZERO(28); // unused
ENTRY_FAULT_ZERO(29); // unused
ENTRY_FAULT_ZERO(30); // unused
ENTRY_FAULT_ZERO(31); // unused

system_calls:

    .long do_sleep                /* 0 */
    .long do_usleep
    .long do_getchar
    .long do_putchar
    .long do_geterreur
    .long do_console_create       /* 5 */
    .long do_exec
    .long do_exit
    .long do_getpid
    .long do_getuid
    .long do_setuid               /* 10 */
    .long do_addpriority
    .long do_mount
    .long do_open
    .long do_read
    .long do_write                /* 15 */
    .long do_seek
    .long do_close
    .long do_pipe
    .long do_page_alloc
    .long do_page_partage         /* 20 */
    .long do_gettime
    .long do_uptime
    .long do_P
    .long do_V
    .long do_fcntl                /* 25 */
    .long do_file
    .long do_get_free_sem
    .long do_kill
    .long do_get_used_mem
    .long do_get_processes        /* 30 */
    .long do_wait_child
    .long do_page_free
    .long do_setxy
    .long do_getconsole
    .long do_wait                 /* 35 */
    .long do_rawip
    .long do_ioctl
    .long do_socket
    .long do_addip
    .long do_keymap               /* 40 */
fin_system_calls:


getebp:
    mov %ebp,%eax
    ret



