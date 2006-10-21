/* $Id: interrupt.h,v 1.4 2006/10/21 14:33:34 rmp91 Exp $ */

/*
 * interrupt.h
 *
 * Hardware interrupts (IRQs) handling
 */

#ifndef __INTERRUPT_BABUX_HEADER_FILE_
#define __INTERRUPT_BABUX_HEADER_FILE_

void init_interrupt();
void register_irq(unsigned int number, void (*callback)(unsigned int interrupt, struct process_context * context));

#endif

