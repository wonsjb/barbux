/* $Id: bkdb.h,v 1.1 2006/10/08 22:22:50 rmp91 Exp $ */

/*
 * bkdb.h
 *
 * Barbux Kernel DeBugger
 */

#ifndef __BKDB_H__
#define __BKDB_H__

/* Assembly routines */
void *get_ebp (void);

/* Main functions */
void print_call_trace(void *ebp, int (*printfn)(const char *fmt, ...));

#endif	/* __BKDB__H__ */

