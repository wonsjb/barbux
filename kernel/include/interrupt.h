/* $Id: interrupt.h,v 1.6 2006/11/11 16:50:43 rmp91 Exp $ */

/*
 * interrupt.h
 *
 * Hardware interrupts (IRQs) handling
 */

#ifndef __INTERRUPT_BABUX_HEADER_FILE_
#define __INTERRUPT_BABUX_HEADER_FILE_

#include <process.h>
#include <features.h>
#include <idt.h>

void init_interrupt();
void register_irq(unsigned int number, void (*callback)(unsigned int interrupt, struct trap_frame *tf));

/* Local interrupt enable/disable */

#define cli() __asm__("cli")
#define sti() __asm__("sti")
    
static inline unsigned long irq_enable(void)
{
    unsigned long flags = get_eflags();
    sti();
    return flags;
}

static inline unsigned long irq_disable(void)
{
    unsigned long flags = get_eflags();
    cli();
    return flags;
}

static inline void irq_restore(unsigned long flags)
{
    set_eflags(flags);
}

#endif

