/* $Id: cpuid.h,v 1.1 2004/07/02 08:04:38 rmp91 Exp $ */

#ifndef __CPUID_H__
#define __CPUID_H__


struct cpuinfo {
	char vendor_str[13];
	uint8_t max_cpuid, max_ext_cpuid;
	uint8_t type;
	uint8_t family, model, stepping;
	uint32_t features, features2;
	uint8_t brand_id;
	uint8_t cflush_sz;
	uint8_t ht_count;
	uint8_t apic_id;
	uint32_t tlb_info[4];
	char brand_str[49];
};

/* Features flags */


/* Assembly routines */
void do_cpuid (uint32_t fn, uint32_t *regs);
int cpuid_probe (void);

void identify_cpu (void);
void print_cpuinfo (struct cpuinfo c);

#endif	/* __CPUID__H__ */

