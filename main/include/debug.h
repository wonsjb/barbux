/* $Id: debug.h,v 1.1 2004/06/29 09:01:59 rmp91 Exp $ */

#ifndef __DEBUG_H__
#define __DEBUG_H__

/* Assembly routines */
void build_call_trace (void **trace, int count, void *ebp);
void *get_ebp (void);

void print_call_trace (void **trace, int count);

#endif	/* __DEBUG__H__ */

