/* $Id: i386.c,v 1.1 2006/10/21 14:34:34 rmp91 Exp $ */

#include <string.h>

#ifndef BVM
#include <mem.h>
#endif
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
extern char *command_line;
/* cpu0 struct is needed before malloc() is ready */
static struct cpu cpu0;
/* i386 IDT */
idt_entry_t *idt;
extern idt_entry_t idtstore;
/* Multiboot info (i386 kernel loader) */
multiboot_info_t *mbi;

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

