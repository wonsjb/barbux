/* $Id: cpu.h,v 1.2 2006/10/21 14:33:34 rmp91 Exp $ */

/*
 * cpu.h
 * 
 * Generic structure and functions to handle CPUs
 */

#ifndef _CPU_H_
#define _CPU_H_

#include <cpuid.h>
#include <cpudata.h>
#ifdef BVM
#include <pmap.h>
#endif

struct cpu {
	int id;			/* software id (hardware id is in arch-dep structs) */
#ifdef BVM	
	struct pmap *pmap;	/* currently active pmap on this cpu */
#endif
	int flags;
	struct cpuinfo infos;	/* arch-dependent infos (vendor, model, features....) */
	arch_cpu_t data;	/* arch-dependent data */
	/* For later: lock and interrupt handling data? */
};

/* CPU flags */
#define CPU_ONLINE	1	/* Is CPU ready? */

#ifndef MAX_CPUS
#define MAX_CPUS 1
#endif

extern struct cpu *cpu_table[];	/* CPU table */
extern int cpu_count;		/* # of online CPUs */

int cpu_add(struct cpu *);	/* register a new CPU (called by CPUs probing code) */

/* Defined by arch-dependent code */
struct cpu *curcpu(void);		/* return a pointer on the current running CPU */
int cpu_probe(void);			/* probe for additional CPUs */
void cpu0_init(struct cpu *);		/* init the bootstrap CPU */
void cpun_init(struct cpu *);		/* init a secondary CPU */
void cpu_identify(struct cpu *);	/* identify the running CPU */
void cpu_print(struct cpu *);		/* print CPU infos */
void cpus_print(void);			/* print CPUs infos */

#endif	/* _CPU_H_ */

