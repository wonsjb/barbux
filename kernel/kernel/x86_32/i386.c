/* $Id: i386.c,v 1.1 2008/03/23 05:26:52 barbux Exp $ */

#include <string.h>

#ifndef BVM
#include <mem.h>
#endif
#include <barbux.h>
#include <cpu.h>
#include <multiboot.h>
#include <paging.h>
#include <panic.h>
#include <module.h>
#include <traps.h>
#include <idt.h>
#include <interrupt.h>

static void mb_parse_cmdline(void);

/* Command line storage is in kernel/main.c */
extern char command_line[];
/* cpu0 struct is needed before malloc() is ready */
static struct cpu cpu0;
/* i386 IDT */
idt_entry_t *idt;
extern idt_entry_t idtstore;
/* Multiboot info (i386 kernel loader) */
multiboot_info_t *mbi;
/* ASM function for fork() return */
void schedule_finish(void);

/*
 * init_hardware_context()
 *
 * Setup hardware context of a newly created process
 */

void init_hardware_context(struct process *p, vaddr_t code_addr, vaddr_t stack_addr)
{
    struct trap_frame *tf;
    unsigned long *ptr;

    /*
     * Fake a trap frame on top of the kernel stack.
     * See switch_task() in kernel/entry.S for more info about stack layout on process switch
     */
    tf = (struct trap_frame *) (p->stack - (sizeof(struct trap_frame) + sizeof (long)));
    memset(tf, 0, sizeof(struct trap_frame));

    ptr = (unsigned long *) tf;
    ptr--;
    
    tf->esp = stack_addr;
    tf->eip = code_addr;
    tf->eflags = DEFAULT_EFLAGS;
    if (p->kernel) {
        tf->cs = KERNEL_CS;
        tf->ds = KERNEL_DS;
        tf->es = KERNEL_DS;
        tf->fs = KERNEL_DS;
        tf->gs = KERNEL_DS;
        tf->ss = KERNEL_DS;
        *ptr = (unsigned long) KERNEL_PG_DIR;
    }
    else {
        tf->cs = USER_CS;
        tf->ds = USER_DS;
        tf->es = USER_DS;
        tf->fs = USER_DS;
        tf->gs = USER_DS;
        tf->ss = USER_DS;
        *ptr = mm_get_phys_cr3(p->space);
    }
    ptr--;
    *ptr = (unsigned long) schedule_finish;
    ptr--;
    *ptr = 0; /* Fake %ebp */

    p->context.esp = (unsigned long) ptr;
}


/*
 * setup_i386()
 *
 * Arch-dependent kernel setup.
 * Initialize cpu, trap, irqs, mmu, ...
 */

void setup_i386(unsigned long magic, multiboot_info_t * _mbi)
{
    /* Verify the load signature */
    if (magic != MULTIBOOT_BOOTLOADER_MAGIC)
    {
        panic("Multiboot loader is mandatory for loading barbux");
    }
    
    /* Get bootstrap cpu online */
    memset (&cpu0, 0, sizeof(struct cpu));
    cpu0_init(&cpu0);

    /* Parse command line */
    mbi = _mbi;
    mb_parse_cmdline();

#ifndef BVM
    /* Initialize the MMU */
    mm_init ();
#endif

    /* Initialize traps and IRQs */
    idt = (idt_entry_t *) &idtstore;
    traps_init();
    init_interrupt();
}

/*
 * mb_parse_commandline()
 * 
 * Parse multiboot command line
 */

static void mb_parse_cmdline(void)
{
	memset(command_line, 0, 256);
	if (mbi->flags & 0x4)
		strcpy (command_line, (char *) mbi->cmdline);
	else
		strcpy (command_line, "");
	/* TODO */
}

/*
 * bmodules_startup()
 *
 * Arch-dependent function to run kernel modules loaded at boot time
 */

void bmodules_startup(void)
{
	mb_load_modules(mbi);
}

