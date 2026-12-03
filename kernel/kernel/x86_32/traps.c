/* $Id: traps.c,v 1.1 2008/03/23 05:26:52 barbux Exp $ */

/*
 * traps.c
 *
 * i386 traps handling
 */

#include <process.h>
#include <console.h>
#ifndef BVM
#include <mem.h>
#endif
#include <features.h>
#include <idt.h>
#include <traps.h>
#include <panic.h>
#include <bkdb.h>

TRAP_HANDLER(0,divide_zero);
TRAP_HANDLER(1,debug_exception);
TRAP_HANDLER(2,NMI_interrupt);
TRAP_HANDLER(3,breakpoint_exception);
TRAP_HANDLER(4,overflow_exception);
TRAP_HANDLER(5,range_exceeded);
TRAP_HANDLER(6,invalid_opcode);
TRAP_HANDLER(7,device_not_available);
TRAP_HANDLER(8,double_fault);
TRAP_HANDLER(9,segment_overrun);
TRAP_HANDLER(10,invalid_TSS);
TRAP_HANDLER(11,segment_not_present);
TRAP_HANDLER(12,stack_fault);
TRAP_HANDLER(13,general_protection);
TRAP_HANDLER(14,page_fault);
TRAP_HANDLER(16,floating_point_error);

/*
 * traps_init()
 *
 * Initialize the traps handlers
 */

#define setup_trap_handler(vector)  set_trap_gate(vector,trap_entry_##vector)

void traps_init(void)
{
    setup_trap_handler(0);
    setup_trap_handler(1);
    setup_trap_handler(2);
    setup_trap_handler(3);
    setup_trap_handler(4);
    setup_trap_handler(5);
    setup_trap_handler(6);
    setup_trap_handler(7);
    setup_trap_handler(8);
    setup_trap_handler(9);
    setup_trap_handler(10);
    setup_trap_handler(11);
    setup_trap_handler(12);
    setup_trap_handler(13);
    setup_trap_handler(14);
    setup_trap_handler(16);

    set_system_gate(0x69, system_call);
}


/*
 * early_trap()
 *
 * Handle an early trap (ie: print debug info and freeze)
 */

void early_trap(struct early_trap_frame *tf)
{
	int (*printfn)(const char *, ...);

	if (console_initialized)
		printfn = printk_r;
	else
		printfn = early_printk;

	/* Show faulting address and registers */
	printfn("Fatal early trap %d at 0x%x:0x%x, code 0x%x\n"
		"eax 0x%x ebx 0x%x ecx 0x%x edx 0x%x\n"
		"esi 0x%x edi 0x%x ebp 0x%x\n"
		"ds %x es %x fs %x gs %x\n",
		tf->vector,
		tf->cs, tf->eip, tf->code,
		tf->eax, tf->ebx, tf->ecx, tf->edx,
		tf->esi, tf->edi, tf->ebp,
		tf->ds, tf->es, tf->fs, tf->gs);

	/* Show stack */
	print_call_trace((void *) tf->ebp, printfn);
}

/*
 * Traps handlers
 */

void divide_zero(struct trap_frame *tf)
{
    get_system_cr3();
    if ((tf->cs & 3) == 3) {
        printk("PID %d killed: divide error\n",current->pid);
        process_exit(current);
    }
    else
        panic("division by zero in kernel mode");
}

void double_fault(struct trap_frame *tf)
{
    get_system_cr3();
    panic("double fault");
}

void page_fault(struct trap_frame *tf)
{
    unsigned long cr2 = get_cr2();

    get_system_cr3();

    if (tf->code & 0x4) {
        printk("PID %d killed: page fault at 0x%x:0x%.8x\n", current->pid, tf->cs, tf->eip);
        process_exit(current);
    }
    else {
        printk("Page fault at 0x%.8x: access to 0x%.8x denied: %s\n",
            tf->eip, cr2, (tf->code & 0x1) ? "page is read-only" : "page not present");
        panic("fatal page fault in kernel mode");
    }
}

void general_protection(struct trap_frame *tf)
{
    get_system_cr3();

    if ((tf->cs & 3) == 3) {
        printk("PID %d killed: general protection fault\n",current->pid);
        process_exit(current);
    }
    else {
        printk("General protection fault at 0x%.8x: 0x%x\n", tf->eip, tf->code);
        panic("fatal general protection fault in kernel mode");
    }
}

void debug_exception(struct trap_frame *tf)
{
    get_system_cr3();
    panic("Debug Exception");
}

void NMI_interrupt(struct trap_frame *tf)
{
    get_system_cr3();
    panic("NMI Interrupt");
}

void breakpoint_exception(struct trap_frame *tf)
{
    get_system_cr3();
    panic("Breakpoint Exception");
}

void overflow_exception(struct trap_frame *tf)
{
    get_system_cr3();
    panic("Overflow Exception");
}

void range_exceeded(struct trap_frame *tf)
{
    get_system_cr3();
    panic("Range Exceeded");
}

void invalid_opcode(struct trap_frame *tf)
{
    get_system_cr3();
    if ((tf->cs & 0x3) == 0x3) {
        printk("PID %d killed: invalid opcode\n", current->pid);
        process_exit(current);
    }
    else {
        printk("Invalid opcode at 0x%.8x\n", tf->eip);
        panic("fatal invalid opcode in kernel mode");
    }
}

void device_not_available(struct trap_frame *tf)
{
    get_system_cr3();
    panic("Device Not Available");
}

void segment_overrun(struct trap_frame *tf)
{
    get_system_cr3();
    panic("Segment Overrun");
}

void invalid_TSS(struct trap_frame *tf)
{
    get_system_cr3();
    panic("Invalid TSS");
}

void segment_not_present(struct trap_frame *tf)
{
    get_system_cr3();
    if ((tf->cs & 0x3) == 0x3) {
        printk("PID %d killed: segment not present\n", current->pid);
        process_exit(current);
    }
    else {
        printk("Segment not present fault at 0x%.8x: 0x%x\n", tf->eip, tf->code);
        panic("fatal segment not present fault in kernel mode");
    }
}

void stack_fault(struct trap_frame *tf)
{
    get_system_cr3();
    if ((tf->cs & 0x3) == 0x3) {
        printk("PID %d killed: stack fault\n", current->pid);
        process_exit(current);
    }
    else {
        printk("Stack fault at 0x%.8x: 0x%x\n", tf->eip, tf->code);
        panic("fatal stack fault in kernel mode");
    }
}

void floating_point_error(struct trap_frame *tf)
{
    get_system_cr3();
    panic("Floating-Point Error");
}

/*
 * trap_frame_dump()
 *
 * Dump a trap_frame
 */

void trap_frame_dump(struct trap_frame *tf)
{
	int (*printfn)(const char *, ...);

	if (console_initialized)
		printfn = printk;
	else
		printfn = early_printk;

	printfn("trap_frame at 0x%.8x\n"
        "cs:eip 0x%x:0x%x, code 0x%x\n"
		"eax 0x%x ebx 0x%x ecx 0x%x edx 0x%x\n"
		"esi 0x%x edi 0x%x ebp 0x%x\n"
		"ds %x es %x fs %x gs %x\n",
        tf,
		tf->cs, tf->eip, tf->code,
		tf->eax, tf->ebx, tf->ecx, tf->edx,
		tf->esi, tf->edi, tf->ebp,
		tf->ds, tf->es, tf->fs, tf->gs);
}
