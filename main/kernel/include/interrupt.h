#ifndef __INTERRUPT_BABUX_HEADER_FILE_
#define __INTERRUPT_BABUX_HEADER_FILE_

void register_soft_interrupt(unsigned int number, void (*callback)(void * addr,unsigned long code,struct process_context * context));
void register_hard_interrupt(unsigned int number, void (*callback)(unsigned int interrupt, struct process_context * context));


#endif
