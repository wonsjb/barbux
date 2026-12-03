use core::arch::global_asm;

unsafe extern "C" {
    pub fn schedule_finish();
    pub fn system_call();
}

global_asm!(
    r#"
    .text
    .globl system_call, kschedule, schedule_finish

    .macro SAVE_ALL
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
    .endm

    .macro RESTORE_ALL
    popl %ebx
    popl %ecx
    popl %edx
    popl %esi
    popl %edi
    popl %ebp
    popl %eax
    movw %ax, %ds
    popl %eax
    movw %ax, %es
    popl %eax
    movw %ax, %fs
    popl %eax
    movw %ax, %gs
    popl %eax
    .endm

    .macro KERSEG
    movw $0x18, %ax
    movw %ax, %ds
    movw %ax, %es
    movw %ax, %fs
    movw %ax, %gs
    .endm

    .macro ENTRY_FAULT_ERROR vector, func
    .globl trap_entry_\vector
    .align 4
trap_entry_\vector:
    cli
    SAVE_ALL
    KERSEG
    movl %esp, %ebp
    pushl %ebp
    call \func
    addl $4, %esp
    jmp fault_ret
    .endm

    .macro ENTRY_FAULT_ZERO vector, func
    .globl trap_entry_\vector
    .align 4
trap_entry_\vector:
    cli
    pushl $0
    SAVE_ALL
    KERSEG
    movl %esp, %ebp
    pushl %ebp
    call \func
    addl $4, %esp
    jmp fault_ret
    .endm

    .macro ENTRY_HARD number
    .globl irq_entry_\number
    .align 4
irq_entry_\number:
    pushl $0
    SAVE_ALL
    KERSEG
    movl %esp, %ebp
    pushl %ebp
    pushl $\number
    call irq_dispatcher
    addl $8, %esp
    jmp irq_ret
    .endm

    .align 4
system_call:
    cli
    pushl $0
    SAVE_ALL
    KERSEG

    movl %esp, %ebp
    movl 0x28(%ebp), %eax

    shll $2, %eax
    addl $system_calls, %eax
    cmpl $system_calls, %eax
    jl 1f
    cmpl $fin_system_calls, %eax
    jge 1f
    movl (%eax), %eax
    call *%eax
2:
    movl %eax, 0x28(%esp)
    jmp syscall_ret
1:
    movl $-10, %eax
    jmp 2b

irq_ret:
fault_ret:
    xorl %eax, %eax
    movw 0x34(%esp), %ax
    testl $0x3, %eax
    jne syscall_ret

do_iret:
    RESTORE_ALL
    addl $4, %esp
    iret

syscall_ret:
    cmpl $1, reschedule
    jne do_iret
    jmp do_schedule

do_schedule:
    movl %cr3, %eax
    pushl %eax
    movl $barbux_pg_dir_addr, %eax
    movl %eax, %cr3

    call schedule
    movl %eax, %edi
    movl current, %esi

    cmpl %esi, %edi
    je schedule_finish

    call switch_task

schedule_finish:
    popl %eax
    movl %eax, %cr3
    jmp do_iret

kschedule:
    pushl %ebp
    movl %esp, %ebp

    pushfl
    cli
    pushl $0x10
    pushl $kschedule_resume
    pushl $0
    SAVE_ALL
    jmp do_schedule

kschedule_resume:
    popl %ebp
    ret

switch_task:
    pushl %ebp
    movl %esp, %ebp

    movl %esp, 0(%esi)
    movl 0(%edi), %esp
    movl %edi, current

    movl 4(%edi), %eax
    movl $tss_systeme, %edi
    movl %eax, 4(%edi)

    popl %ebp
    ret

    ENTRY_HARD 0
    ENTRY_HARD 1
    ENTRY_HARD 2
    ENTRY_HARD 3
    ENTRY_HARD 4
    ENTRY_HARD 5
    ENTRY_HARD 6
    ENTRY_HARD 7
    ENTRY_HARD 8
    ENTRY_HARD 9
    ENTRY_HARD 10
    ENTRY_HARD 11
    ENTRY_HARD 12
    ENTRY_HARD 13
    ENTRY_HARD 14
    ENTRY_HARD 15
    ENTRY_HARD 16
    ENTRY_HARD 17
    ENTRY_HARD 18
    ENTRY_HARD 19
    ENTRY_HARD 20
    ENTRY_HARD 21
    ENTRY_HARD 22
    ENTRY_HARD 23
    ENTRY_HARD 24
    ENTRY_HARD 25
    ENTRY_HARD 26
    ENTRY_HARD 27
    ENTRY_HARD 28
    ENTRY_HARD 29
    ENTRY_HARD 30
    ENTRY_HARD 31

    ENTRY_FAULT_ZERO  0,  divide_zero
    ENTRY_FAULT_ZERO  1,  debug_exception
    ENTRY_FAULT_ZERO  2,  NMI_interrupt
    ENTRY_FAULT_ZERO  3,  breakpoint_exception
    ENTRY_FAULT_ZERO  4,  overflow_exception
    ENTRY_FAULT_ZERO  5,  range_exceeded
    ENTRY_FAULT_ZERO  6,  invalid_opcode
    ENTRY_FAULT_ZERO  7,  device_not_available
    ENTRY_FAULT_ERROR 8,  double_fault
    ENTRY_FAULT_ZERO  9,  segment_overrun
    ENTRY_FAULT_ERROR 10, invalid_TSS
    ENTRY_FAULT_ERROR 11, segment_not_present
    ENTRY_FAULT_ERROR 12, stack_fault
    ENTRY_FAULT_ERROR 13, general_protection
    ENTRY_FAULT_ERROR 14, page_fault
    ENTRY_FAULT_ZERO  16, floating_point_error

    .align 4
system_calls:
    .long do_sleep
    .long do_usleep
    .long do_getchar
    .long do_putchar
    .long do_geterreur
    .long do_console_create
    .long do_exec
    .long do_exit
    .long do_getpid
    .long do_getuid
    .long do_setuid
    .long do_addpriority
    .long do_mount
    .long do_open
    .long do_read
    .long do_write
    .long do_seek
    .long do_close
    .long do_pipe
    .long do_page_alloc
    .long do_page_partage
    .long do_gettime
    .long do_uptime
    .long do_P
    .long do_V
    .long do_fcntl
    .long do_file
    .long do_get_free_sem
    .long do_kill
    .long do_get_used_mem
    .long do_get_processes
    .long do_wait_child
    .long do_page_free
    .long do_setxy
    .long do_getconsole
    .long do_wait
    .long do_rawip
    .long do_ioctl
    .long do_socket
    .long do_addip
    .long do_keymap
fin_system_calls:
    "#,
    options(att_syntax)
);
