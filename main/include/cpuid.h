/* $Id: cpuid.h,v 1.4 2004/07/05 07:41:29 rmp91 Exp $ */

#ifndef __CPUID_H__
#define __CPUID_H__


struct cpuinfo {
	uint8_t x86;	/* x86 level */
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
	const char *vendor_name;
	const char *model_name;
};

extern struct cpuinfo cpuinfos;

/* Features flags */
#define CPUID_FEAT_FPU		0
#define CPUID_FEAT_VME		1
#define CPUID_FEAT_DE		2
#define CPUID_FEAT_PSE		3
#define CPUID_FEAT_TSC		4
#define CPUID_FEAT_MSR		5
#define CPUID_FEAT_PAE		6
#define CPUID_FEAT_MCE		7
#define CPUID_FEAT_CX8		8
#define CPUID_FEAT_APIC		9

#define CPUID_FEAT_SEP		11
#define CPUID_FEAT_MTRR		12
#define CPUID_FEAT_PGE		13
#define CPUID_FEAT_MCA		14
#define CPUID_FEAT_CMOV		15
#define CPUID_FEAT_PAT		16
#define CPUID_FEAT_PSE36	17
#define CPUID_FEAT_PSN		18
#define CPUID_FEAT_CLFSH	19

#define CPUID_FEAT_DS		21
#define CPUID_FEAT_ACPI		22
#define CPUID_FEAT_MMX		23
#define CPUID_FEAT_FXSR		24
#define CPUID_FEAT_SSE		25
#define CPUID_FEAT_SSE2		26
#define CPUID_FEAT_SS		27
#define CPUID_FEAT_HTT		28
#define CPUID_FEAT_TM		29

#define CPUID_FEAT_PBE		31

#define CPUID_FEAT2_SSE3	0
#define CPUID_FEAT2_MONITOR	3
#define CPUID_FEAT2_DSCPL	4
#define CPUID_FEAT2_EIST	7
#define CPUID_FEAT2_TM2		8
#define CPUID_FEAT2_CID		10
#define CPUID_FEAT2_xPTR	14

#define CPU_HAS_FEATURE(cpu, feat)	\
	(cpu.features & (1 << feat))

/* Assembly routines */
void do_cpuid (uint32_t fn, uint32_t *regs);
int cpuid_probe (void);

void identify_cpu (void);
void print_cpuinfo (struct cpuinfo c);

#endif	/* __CPUID_H__ */

