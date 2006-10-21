/* $Id: traps.c,v 1.1 2006/10/21 13:18:15 rmp91 Exp $ */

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
#include <btypes.h>
#include <idt.h>
#include <traps.h>
#include <paging.h>
#include <panic.h>
#include <bkdb.h>
#include <io.h>


TRAP_HANDLER(divide_zero);
TRAP_HANDLER(double_fault);
TRAP_HANDLER(page_fault);
TRAP_HANDLER(general_protection);
TRAP_HANDLER(debug_exception);
TRAP_HANDLER(NMI_interrupt);
TRAP_HANDLER(breakpoint_exception);
TRAP_HANDLER(breakpoint_exception);
TRAP_HANDLER(overflow_exception);
TRAP_HANDLER(range_exceeded);
TRAP_HANDLER(invalid_opcode);
TRAP_HANDLER(device_not_available);
TRAP_HANDLER(segment_overrun);
TRAP_HANDLER(invalid_TSS);
TRAP_HANDLER(segment_not_present);
TRAP_HANDLER(stack_fault);
TRAP_HANDLER(floating_point_error);

/*
 * traps_init()
 *
 * Initialize the traps handlers
 */

void traps_init(void)
{
    set_trap_gate(0, divide_zero);
    set_trap_gate(1, debug_exception);
    set_trap_gate(2, NMI_interrupt);
    set_trap_gate(3, breakpoint_exception);
    set_trap_gate(4, overflow_exception);
    set_trap_gate(5, range_exceeded);
    set_trap_gate(6, invalid_opcode);
    set_trap_gate(7, device_not_available);
    set_trap_gate(8, double_fault);
    set_trap_gate(9, segment_overrun);
    set_trap_gate(10, invalid_TSS);
    set_trap_gate(11, segment_not_present);
    set_trap_gate(12, stack_fault);
    set_trap_gate(13, general_protection);
    set_trap_gate(14, page_fault);
    set_trap_gate(16, floating_point_error);

    set_system_gate(0x69, &system_call);
}


/*
 * early_trap()
 *
 * Handle an early trap (ie: print debug info and freeze)
 */

void early_trap(struct trap_frame *tf)
{
	int (*printfn)(const char *, ...);

	if (console_initialized)
		printfn = printk;
	else
		printfn = early_printk;

	/* Show faulting address and registers */
	printfn("Fatal early trap %d at 0x%x:0x%x, code 0x%x\n"
		"eax 0x%x ebx 0x%x ecx 0x%x edx 0x%x\n"
		"esi 0x%x edi 0x%x ebp 0x%x\n"
		"ds %x es %x es %x fs %x\n",
		tf->vector,
		tf->cs, tf->eip, tf->code,
		tf->eax, tf->ebx, tf->ecx, tf->edx,
		tf->esi, tf->edi, tf->ebp,
		tf->ds, tf->es, tf->fs, tf->gs);

	/* Show stack */
	print_call_trace((void *) tf->ebp, printfn);
}

/*
 * early_int()
 *
 * Handle an early IRQ (ie: print debug info and freeze)
 */

void early_int(struct trap_frame *tf)
{
	int (*printfn)(const char *, ...);

	if (console_initialized)
		printfn = printk;
	else
		printfn = early_printk;

	/* Show faulting address and registers */
	printfn("Fatal early IRQ %d at 0x%x:0x%x, code 0x%x\n"
		"eax 0x%x ebx 0x%x ecx 0x%x edx 0x%x\n"
		"esi 0x%x edi 0x%x ebp 0x%x\n"
		"ds %x es %x es %x fs %x\n",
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

void * getpile(int sexe)
{
    void * aPile = &sexe ;
    return aPile;
}

void do_divide_zero(void * addr,unsigned long code,struct process_context * context)
{
    get_system_cr3();
    printk("Divide by zero process number %d killed\n",current->pid);
    affiche_process(context);

    current->state=MORT;
    current->ttl=0;

    reschedule = 1;
    return;
}

void do_double_fault(void * addr,unsigned long code,struct process_context * context)
{
    get_system_cr3();
    panic("Double faute");
}

void do_page_fault(void * addr,unsigned long code,struct process_context *context)
{
    get_system_cr3();
    printk("Page fault, process number %d killed\n",current->pid);
    printk("Process %s\n",(current->systeme==1)?"system":"user");
    printk("stack = %x \n",getpile(2));
    current->state=MORT;
    current->ttl=0;
    affiche_process(context);
    printk ("Access address : 0x%x\n", addr);
    printk ("Error code: 0x%x\n", code);
    printk("Caused by %s\n",((code & 1)==1)?"a protection violation":"not present page");
    printk("Acces was : %s\n",((code & 2)==2)?"write":"read");
    printk("Acces in %s mode\n",((code & 4)==4)?"user":"superviser");
    printk("Fault %scaused by reserved bit\n",((code & 8)==8)?"":"not ");
    printk("Scheduler : %s\n",(scheduling==1)?"on":"off");
    if ((code & 4)==0) kernel_panic();
    reschedule = 1;
    return;
}

void do_general_protection(void * addr,unsigned long code,struct process_context * context)
{
    get_system_cr3();
    printk("Protection general error, process number %d killed\n",current->pid);
    printk("Error code : %d (0x%x)\n",code,code);
    printk("Processus %s\n",(current->systeme==1)?"system":"user");

    printk("stack = %x \n",getpile(2));
    current->state=MORT;
    current->ttl=0;

    affiche_process(context);
    if((context->cs & 3)==0) kernel_panic();

    reschedule = 1;
    return;
}

void do_debug_exception(void * addr,unsigned long code,struct process_context * context)
{
    get_system_cr3();
    panic("Debug Exception");
}

void do_NMI_interrupt(void * addr,unsigned long code,struct process_context * context)
{
    get_system_cr3();
    panic("NMI Interrupt");
}

void do_breakpoint_exception(void * addr,unsigned long code,struct process_context * context)
{
    get_system_cr3();
    panic("Breakpoint Exception");
}

void do_overflow_exception(void * addr,unsigned long code,struct process_context * context)
{
    get_system_cr3();
    panic("Overflow Exception");
}

void do_range_exceeded(void * addr,unsigned long code,struct process_context * context)
{
    get_system_cr3();
    panic("Range Exceeded");
}

void do_invalid_opcode(void * addr,unsigned long code,struct process_context *ebb)
{
    char * a;
    get_system_cr3();
    printk("Invalid opcode\n");
    affiche_process(ebb);
    a=(char*) ebb->eip;
    printk("%x %x %x %x %x %x %x %x %x %x\n",a[0],a[1],a[2],a[3],a[4],a[5],a[6],a[7],a[8],a[9]);
    current->state=MORT;
    current->ttl=0;

    reschedule = 1;
    return;
}

void do_device_not_available(void * addr,unsigned long code,struct process_context * context)
{
    get_system_cr3();
    panic("Device Not Available");
}

void do_segment_overrun(void * addr,unsigned long code,struct process_context * context)
{
    get_system_cr3();
    panic("Segment Overrun");
}

void do_invalid_TSS(void * addr,unsigned long code,struct process_context * context)
{
    get_system_cr3();
    panic("Invalid TSS");
}

void do_segment_not_present(void * addr,unsigned long code,struct process_context * context)
{
    get_system_cr3();
    panic("Segment Not Present");
}

void do_stack_fault(void * addr,unsigned long code,struct process_context * context)
{
    get_system_cr3();
    panic("Stack Fault");
}

void do_floating_point_error(void * addr,unsigned long code,struct process_context * context)
{
    get_system_cr3();
    panic("Floating-Point Error");
}

