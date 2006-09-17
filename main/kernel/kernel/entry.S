/* $Id: entry.S,v 1.7 2006/09/17 20:54:08 barbux Exp $ */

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

#define ENTRY_PRELUDE(func) \
.globl func;\
func: \
    cli;

#define ENTRY_FAULT(func) \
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
    call do_##func;\
    popl %eax;\
    popl %eax;\
    jmp switch_task_4;

#define ENTRY_FAULT_ERROR(fault) \
    ENTRY_PRELUDE(fault) \
    ENTRY_FAULT(fault)

#define ENTRY_FAULT_ZERO(fault) \
    ENTRY_PRELUDE(fault) \
    pushl $0; \
    ENTRY_FAULT(fault)

#define ENTRY_HARD(fonc_asm,fonc_c) \
    ENTRY_PRELUDE(fonc_asm) \
    PUSHALL2;\
    KERSEG;\
    call fonc_c ;\
    POPALL;\
    sti;\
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

    sti                                 // re enable interuptions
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

    cmpl $1,resystem                    // check if the sheduler woke up a process
    je system_call                      // waiting for a blocking system_call
                                        // but this is crap, and not really used
                                        // only P/V systems calls actually used this old
                                        // way to do blocking system calls
                                        // TODO : I should migrate them to the new go_to_sleep()
                                        // function and remove the state called SYSTEM and
                                        // this resystem variable

    sti                                 // if not just re enable interrupts and give
    iret                                // control back to user process

fin_switch_task:


ENTRY_HARD(floppy_interrupt,irq6);

ENTRY_HARD(hd_interrupt,do_hd);

ENTRY_HARD(network_interrupt,do_network);

ENTRY_HARD(clavier, do_clavier);


system_call:
    cli

    movl $0 , process_en_attente
    movl $0 , resystem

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
    addl $system_calls,%eax
    cmpl $system_calls,%eax     # ici on verifie que l appel systeme demande est valide
    jl 1f
    cmpl $fin_system_calls,%eax
    jge 1f
    movl (%eax),%eax
    call *%eax   # facon interessante de gerer les interruptions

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

    cmpl $1, process_en_attente
    je switch_task_4

    cmp $1,reschedule
    je switch_task_4

    sti
    iret

1:
    movl $-10,%eax
    jmp 2b

ENTRY_FAULT_ERROR(seg_fault);
ENTRY_FAULT_ZERO(invalid_opcode);
ENTRY_FAULT_ERROR(pge);
ENTRY_FAULT_ZERO(divide_zero);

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



