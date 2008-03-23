/* $Id: features.S,v 1.1 2008/03/23 05:26:52 barbux Exp $
 *
 * IA-32 control registers features enabling & disabling
 * Model Specific Registers (MSR) read & write
 *
 */

#define REGISTER_FEATURES(reg)	\
	.globl reg##_feat_enable;	\
	.align 4;			\
	reg##_feat_enable:;		\
		pushl %ebx;		\
		movl 0x8(%esp), %ebx;	\
		pushfl;			\
		cli;			\
		movl %reg, %eax;	\
		orl %ebx, %eax;		\
		movl %eax, %reg;	\
		popfl;			\
		popl %ebx;		\
		ret;			\
					\
	.globl reg##_feat_disable;	\
	.align 4;			\
	reg##_feat_disable:;		\
		pushl %ebx;		\
		movl 0x8(%esp), %ebx;	\
		notl %ebx;		\
		pushfl;			\
		cli;			\
		movl %reg, %eax;	\
		andl %ebx, %eax;	\
		movl %eax, %reg;	\
		popfl;			\
		popl %ebx;		\
		ret;			\


REGISTER_FEATURES(cr0)
REGISTER_FEATURES(cr4)


/* void msr_read (int address, int res[2]) */
.globl msr_read
.align 4

msr_read:
	pushl %ebp
	movl %esp, %ebp

	pushl %ecx
	pushl %edx
	pushl %edi

	movl 0x8(%ebp), %ecx
	rdmsr
	
	movl 0xc(%ebp), %edi
	movl %eax, %ecx
	movl %edx, %eax
	cld
	stosl
	movl %ecx, %eax
	stosl

	popl %edi
	popl %edx
	popl %ecx

	popl %ebp

	ret

/* void msr_write (int address, int val[2]) */
.globl msr_write
.align 4

msr_write:
	pushl %ebp
	movl %esp, %ebp

	pushl %ecx
	pushl %edx
	pushl %esi

	movl 0x8(%ebp), %ecx
	movl 0xc(%ebp), %esi

	cld
	lodsl
	movl %eax, %edx
	lodsl

	wrmsr

	popl %esi
	popl %edx
	popl %ecx

	popl %ebp

	ret

/*
 * get_eflags()
 *
 * Return eflags content
 */

.globl get_eflags
.align 4
get_eflags:
    pushfl
    popl %eax
    ret

/*
 * set_eflags()
 *
 * Change eflags content
 */

.globl set_eflags
.align 4
set_eflags:
    movl 4(%esp), %eax
    pushl %eax
    popfl
    ret

