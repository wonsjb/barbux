/* $Id: entry.S,v 1.1 2008/03/23 05:26:52 barbux Exp $ */

/* Fichier d entree dans le kernel
 * C est par ici que le system repasse en mode systeme
 */

#include <idt.h>
#include <process.h>
#include <segments.h>

.text
.globl system_call, kschedule, schedule_finish, tss_systeme

#define KERSEG \
    movw $0x18, %ax ;\
    movw %ax, %ds ;\
    movw %ax, %es ;\
    movw %ax, %fs ;\
    movw %ax, %gs ;\


/* Software Interrupts (traps) */
#define ENTRY_PRELUDE_SOFT(vector,func) \
.globl trap_entry_##vector ;\
.globl func ;\
.align 4 ;\
trap_entry_##vector: \
    cli;

#define ENTRY_FAULT(vector,func) \
    SAVE_ALL;\
    KERSEG;\
    movl %esp,%ebp;\
    pushl %ebp;\
    call func;\
    addl $4,%esp;\
    jmp fault_ret;

#define ENTRY_FAULT_ERROR(vector,func) \
    ENTRY_PRELUDE_SOFT(vector,func) \
    ENTRY_FAULT(vector,func)

#define ENTRY_FAULT_ZERO(vector,func) \
    ENTRY_PRELUDE_SOFT(vector,func) \
    pushl $0; \
    ENTRY_FAULT(vector,func)


/* Hardware interrupts (IRQ) */
#define ENTRY_HARD(number) \
.globl irq_entry_##number ;\
.align 4 ;\
irq_entry_##number: \
    pushl $0;\
    SAVE_ALL;\
    KERSEG;\
    movl %esp,%ebp;\
    pushl %ebp;\
    pushl $##number; \
    call irq_dispatcher ;\
    addl $8,%esp;\
    jmp irq_ret;


/* System call entry */
.align 4
system_call:
    cli
    pushl $0    # Fake error code, for context compat with traps
    SAVE_ALL
    KERSEG

    # Reload eax (used by KERSEG)
    movl %esp,%ebp
    movl TF_EAX(%ebp),%eax

    shl $2,%eax
    addl $system_calls,%eax         //
    cmpl $system_calls,%eax         // check if the system call is valid
    jl 1f                           //
    cmpl $fin_system_calls,%eax     //
    jge 1f                          //
    movl (%eax),%eax
    call *%eax                      // Actually call the interrupt handler
2:
    # Write error code into trap frame
    movl %eax,TF_EAX(%esp)
    jmp syscall_ret
1:
    movl $-10,%eax
    jmp 2b


/*
 * IRQ/Trap/Syscall return
 *
 * Return function is not (initially) the same, but the context is: a trap frame on top of stack
 */
irq_ret:
fault_ret:
    /* Check if we are returning to kernel mode */
    xorl %eax,%eax
    mov TF_CS(%esp),%ax
    testl $0x3,%eax
    jne syscall_ret
    /* Returning to kernel mode, just pop and iret */
do_iret:
    RESTORE_ALL
    addl $4, %esp   # Discard error code
    iret

syscall_ret:
    /* Returning to user mode, check if we need to resched */
    cmpl $1, reschedule
    jne do_iret
    /* Reschedule needed */
    jmp do_schedule

/*
 * do_schedule()
 *
 * Find a suitable process and switch to it. We expect a trap_frame on the stack
 */
do_schedule:
    # Save current cr3 and load the system one
    movl %cr3,%eax
    pushl %eax
    movl $barbux_pg_dir_addr,%eax
    movl %eax,%cr3
    
    # Call schedule() to get the new process desc
    call schedule
    movl %eax,%edi
    movl current,%esi
    
    # Is the new process different from current?
    cmpl %esi,%edi
    je schedule_finish
    
    # New process, go for it
    call switch_task

schedule_finish:
    # Restore previous cr3 (on top of stack)
    popl %eax
    movl %eax,%cr3
    
    # Let do_iret() reload the rest
    jmp do_iret

/*
 * Task switch and voluntary schedule
 *
 */

/* Fake an interrupt context then call schedule(), used when kernel needs to sleep/wait */
kschedule:
    pushl %ebp
    movl %esp,%ebp

    pushfl
    cli
    pushl $KERNEL_CS
    pushl $kschedule_resume     # resume address
    pushl $0
    SAVE_ALL
    jmp do_schedule

/* Sleeping kernel functions resume execution here */
kschedule_resume:
    popl %ebp
    ret

/*
 * switch_task()
 *
 * Switch from prev (%esi) to next (%edi) proc
 */

switch_task:
    # Procedure prelude, for proper backtrace in case things go wrong...
    pushl %ebp
    movl %esp,%ebp
    
    # Context as already been saved prior to the call to schedule()
    # We just need to save and switch %esp
    
    # 1/ Save current %esp
    movl %esp, PROC_CTX_ESP(%esi)

    # 2/ Load new %esp
    movl PROC_CTX_ESP(%edi), %esp

    # 3/ Update current
    movl %edi, current

    # 4/ Set kernel stack address in TSS
    movl PROC_STACK(%edi), %eax
    movl $tss_systeme, %edi
    movl %eax, TSS_ESP0(%edi)

    # 5/ That's it, return to do_schedule() so it reloads the remaining regs
    # Our stack contains (from top)
    # - saved %ebp
    # - return address (schedule_finish())
    # - saved %cr3
    # - a trap frame

    popl %ebp
    ret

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


ENTRY_FAULT_ZERO(0,divide_zero);
ENTRY_FAULT_ZERO(1,debug_exception);
ENTRY_FAULT_ZERO(2,NMI_interrupt);
ENTRY_FAULT_ZERO(3,breakpoint_exception);
ENTRY_FAULT_ZERO(4,overflow_exception);
ENTRY_FAULT_ZERO(5,range_exceeded);
ENTRY_FAULT_ZERO(6,invalid_opcode);
ENTRY_FAULT_ZERO(7,device_not_available);
ENTRY_FAULT_ERROR(8,double_fault);
ENTRY_FAULT_ZERO(9,segment_overrun);
ENTRY_FAULT_ERROR(10,invalid_TSS);
ENTRY_FAULT_ERROR(11,segment_not_present);
ENTRY_FAULT_ERROR(12,stack_fault);
ENTRY_FAULT_ERROR(13,general_protection);
ENTRY_FAULT_ERROR(14,page_fault);
ENTRY_FAULT_ZERO(16,floating_point_error);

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

