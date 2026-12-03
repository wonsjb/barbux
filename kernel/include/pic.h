#ifndef __PIC_BARBUX_HEADER_FILE_
#define __PIC_BARBUX_HEADER_FILE_


/* gives the interrupt pic base */
int pic_get_base();
/* initialise the pic */
void pic_init();
/* enable (unmask) an interrupt */
void pic_enable_interrupt(unsigned int number);
/* disable (mask) an interrupt */
void pic_disable_interrupt(unsigned int number);
/* ack interrupt */
void pic_ack_interrupt(unsigned int number);

#endif

