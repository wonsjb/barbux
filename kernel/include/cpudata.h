/* $Id: cpudata.h,v 1.1 2006/09/25 14:05:52 rmp91 Exp $ */

/*
 * cpudata.h
 * 
 * i386 specific CPU data
 */

#ifndef _CPUDATA_H_
#define _CPUDATA_H_

#include <btypes.h>

struct i386_cpu_data {
	vaddr_t idt;	/* VA of the CPU IDT */
	vaddr_t gdt;	/* VA of the CPU GDT */
};

typedef struct i386_cpu_data arch_cpu_t;

#endif	/* _CPUDATA_H_ */

