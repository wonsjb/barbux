/* $Id: cpu.c,v 1.2 2006/10/21 14:33:35 rmp91 Exp $ */

/*
 * cpu.c
 *
 * CPU handling
 * 
 */

#include <cpu.h>

struct cpu *cpu_table[MAX_CPUS];
int cpu_count = 0;

/*
 * cpu_add()
 *
 * register a new CPU, add it to the CPU list
 * FIXME: we need a spinlock or something
 */

int cpu_add (struct cpu *cpu)
{
	cpu->id = cpu_count;
	cpu_table[cpu_count] = cpu;
	cpu_count++;

	return cpu_count;
}


/*
 * cpus_print()
 *
 * Print all CPUs infos on the console
 */

void cpus_print (void)
{
	int i;

	for (i = 0; i < cpu_count; i++)
		cpu_print(cpu_table[i]);
}
