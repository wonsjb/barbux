/* $Id: interrupt.h,v 1.3 2006/10/21 13:18:15 rmp91 Exp $ */

/*
 * interrupt.h
 *
 * Hardware interrupts (IRQs) handling
 */

#ifndef __INTERRUPT_BABUX_HEADER_FILE_
#define __INTERRUPT_BABUX_HEADER_FILE_

void register_irq(unsigned int number, void (*callback)(unsigned int interrupt, struct process_context * context));

#endif

