/* $Id: features.h,v 1.3 2006/11/11 16:50:43 rmp91 Exp $
 *
 * IA-32 CPU Features enabling & disabling
 * Model Specific Registers (MSR) reading & writing
 *
 */

#ifndef _FEATURES_H_
#define _FEATURES_H_

#include <paging.h>

#define REG_FEATURE(reg)	\
	void reg##_feat_enable (int feature_bitmask);	\
	void reg##_feat_disable (int feature_bitmask);	\


REG_FEATURE(cr0)
REG_FEATURE(cr4)

/* XXX: please avoid calling cr0_feat_disable(1 << CR0_FEAT_PE)
 * Thanks by advance...
 */

#define CR0_FEAT_PE	0	/* Protection Enable */
#define CR0_FEAT_MP	2	/* Monitor Coprocessor */
#define CR0_FEAT_EM	2	/* x87 Emulation */
#define CR0_FEAT_TS	3	/* Task Switched */
#define CR0_FEAT_ET	4	/* Extension Type */
#define CR0_FEAT_NE	5	/* Numeric Error */
#define CR0_FEAT_WP	16	/* Write Protect */
#define CR0_FEAT_AM	18	/* Align Mask */
#define CR0_FEAT_NW	29	/* Not Write-trough */
#define CR0_FEAT_CD	30	/* Cache Disable */
#define CR0_FEAT_PG	31	/* PaGing */

#define CR4_FEAT_VME		0	/* Virtual-8086 Mode Extension */
#define CR4_FEAT_PVI		1	/* Protected-mode Virtual Interrupts */
#define CR4_FEAT_TSD		2	/* Time Stamp Disable */
#define CR4_FEAT_DE		3	/* Debugging Extensions */
#define CR4_FEAT_PSE		4	/* Page Size Extensions */
#define CR4_FEAT_PAE		5	/* Physical Address Extensions */
#define CR4_FEAT_MCE		6	/* Machine-Check Enable */
#define CR4_FEAT_PGE		7	/* Page Global Enable */
#define CR4_FEAT_PCE		8	/* Performance-monitoring Counter Enable */
#define CR4_FEAT_OSFXSR		9	/* Operating System Support for FXSAVE and FXRSTOR */
#define CR4_FEAT_OSXMMEXCPT	10	/* Operating System Support for Unmasked SIMD Floating Point Exceptions */

/* EFLAGS */
#define DEFAULT_EFLAGS  (0x2 | 0x4 | 0x80 | 0x200)  /* Parity flag / Sign flag / Interrupt flag */


/* Be sure CPU support MSRs before using this functions */
void msr_read (int addr, int *res);
void msr_write (int addr, int *val);

/* EFLAGS register access */
unsigned long get_eflags(void);
void set_eflags(unsigned long);

/* CR2 access */
static inline unsigned long get_cr2()
{
    unsigned long cr2;
    __asm__("movl %%cr2,%0" : "=r" (cr2));
    return cr2;
}

/* CR3 access */
static inline void set_cr3(unsigned long cr3)
{
    __asm__("movl %0,%%cr3" : : "r" (cr3));
}

static inline unsigned long get_cr3(void)
{
    unsigned long cr3;
    __asm__("movl %%cr3,%0" : "=r" (cr3));
    return cr3;
}

/* XXX: find better names */
static inline void get_system_cr3(void)
{
    set_cr3((unsigned long) KERNEL_PG_DIR);
}

static inline void get_user_cr3(void)
{   
    set_cr3(mm_get_phys_cr3(current->space));
}

#endif	/* _FEATURES_H_ */

