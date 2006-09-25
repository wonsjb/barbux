/* $Id: cpuid.h,v 1.2 2006/09/25 14:05:52 rmp91 Exp $ */

/*
 * cpuid.h
 *
 * i386/amd64 CPUs identification
 */

#ifndef __CPUID_H__
#define __CPUID_H__

#include <btypes.h>

typedef enum {
	CPU_VENDOR_UNKNOWN = 0,
	CPU_VENDOR_INTEL,
	CPU_VENDOR_AMD
} cpu_vendor_t;

struct cpuinfo {
	uint8_t x86;	/* x86 level */
	char vendor_str[13];
	cpu_vendor_t vendor;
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

#define INTEL_FEAT_MASK	0xbfeffbff
#define AMD_FEAT_MASK	0x078ffbff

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
/* Reserved */
#define CPUID_FEAT_SEP		11
#define CPUID_FEAT_MTRR		12
#define CPUID_FEAT_PGE		13
#define CPUID_FEAT_MCA		14
#define CPUID_FEAT_CMOV		15
#define CPUID_FEAT_PAT		16
#define CPUID_FEAT_PSE36	17
#define CPUID_FEAT_PSN		18
#define CPUID_FEAT_CLFSH	19
/* Reserved */
#define CPUID_FEAT_DS		21 /* Intel only */
#define CPUID_FEAT_ACPI		22 /* Intel only */
#define CPUID_FEAT_MMX		23
#define CPUID_FEAT_FXSR		24
#define CPUID_FEAT_SSE		25
#define CPUID_FEAT_SSE2		26
#define CPUID_FEAT_SS		27 /* Intel only */
#define CPUID_FEAT_HTT		28 /* Intel only */
#define CPUID_FEAT_TM		29 /* Intel only */
/* Reserved */
#define CPUID_FEAT_PBE		31 /* Intel only */


#define INTEL_FEAT2_MASK	0x00004599

/* Features 2, Intel only */
#define CPUID_INTEL_FEAT_SSE3		0
#define CPUID_INTEL_FEAT_MONITOR	3
#define CPUID_INTEL_FEAT_DSCPL		4
#define CPUID_INTEL_FEAT_EIST		7
#define CPUID_INTEL_FEAT_TM2		8
#define CPUID_INTEL_FEAT_CID		10
#define CPUID_INTEL_FEAT_xPTR		14


#define AMD_FEAT2_MASK	0xe0500000

/* Features 2, AMD only */
#define CPUID_AMD_FEAT_FPU	0
#define CPUID_AMD_FEAT_VME	1
#define CPUID_AMD_FEAT_DE	2
#define CPUID_AMD_FEAT_PSE	3
#define CPUID_AMD_FEAT_TSC	4
#define CPUID_AMD_FEAT_MSR	5
#define CPUID_AMD_FEAT_PAE	6
#define CPUID_AMD_FEAT_MCE	7
#define CPUID_AMD_FEAT_CX8	8
#define CPUID_AMD_FEAT_APIC	9
/* Reserved */
#define CPUID_AMD_FEAT_SEP	11
#define CPUID_AMD_FEAT_MTRR	12
#define CPUID_AMD_FEAT_PGE	13
#define CPUID_AMD_FEAT_MCA	14
#define CPUID_AMD_FEAT_CMOV	15
#define CPUID_AMD_FEAT_PAT	16
#define CPUID_AMD_FEAT_PSE36	17
/* Reserved */
#define CPUID_AMD_FEAT_MP	19
#define CPUID_AMD_FEAT_NX	20 
/* Reserved */
#define CPUID_AMD_FEAT_AMDMMX	22
#define CPUID_AMD_FEAT_MMX	23
#define CPUID_AMD_FEAT_FXSR	24
/* Reserved */
/* Reserved */
/* Reserved */
/* Reserved */
#define CPUID_AMD_FEAT_LM	29
#define CPUID_AMD_FEAT_3DNOW2	30
#define CPUID_AMD_FEAT_3DNOW	31


#define CPU_HAS_FEATURE(cpu, feat)	\
	(cpu.features & (1 << feat))

/* Assembly routines */
void do_cpuid (uint32_t fn, uint32_t *regs);
int cpuid_probe (void);

#endif	/* __CPUID_H__ */

