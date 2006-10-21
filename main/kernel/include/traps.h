/* $Id: traps.h,v 1.1 2006/10/21 13:18:15 rmp91 Exp $ */

/*
 * traps.h
 *
 * i386 traps handling
 */

#ifndef _TRAPS_H_
#define _TRAPS_H_

#ifndef __ASSEMBLY__

#include <process.h>

struct trap_frame {
	uint32_t eax;
	uint32_t ebx;
	uint32_t ecx;
	uint32_t edx;
	uint32_t esi;
	uint32_t edi;
	uint32_t ebp;
	uint32_t ds;
	uint32_t es;
	uint32_t fs;
	uint32_t gs;
	uint32_t vector;
	uint32_t code;
	uint32_t eip;
	uint32_t cs;
	uint32_t eflags;
};

#define TRAP_HANDLER(name)                                      \
void name(void);                                                \
void do_##name(void *,unsigned long, struct process_context *);

void traps_init(void);

#endif /* __ASSEMBLY__ */

#endif	/* _TRAPS_H_ */

