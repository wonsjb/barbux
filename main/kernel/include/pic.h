#ifndef __PIC_BARBUX_HEADER_FILE_
#define __PIC_BARBUX_HEADER_FILE_


// gives the interrupt pic base
int pic_get_base();
// initialise the pic
void pic_init();
// setup new interrupt
void pic_setup_interrupt(unsigned int number);

#endif

