/* $Id: memset.S,v 1.1 2004/06/11 09:03:44 rmp91 Exp $
 *
 * Low-level assembly routines for fast memory setting
 *
 */

#ifdef NEWMM

.globl memset1
.globl memset2
.globl memset4


.align 4

memset1:
	pushl	%ebp
	movl	%esp, %ebp

	pushl %ecx
	pushl %edi

	movl	0x8(%ebp), %edi
	movb	0xf(%ebp), %al
	movl	0x10(%ebp), %ecx

	cld
	rep
	stosb

	popl	%edi
	popl	%ecx

	popl	%ebp
	ret


.align 4

memset2:
	pushl	%ebp
	movl	%esp, %ebp

	pushl %ecx
	pushl %edi

	movl	0x8(%ebp), %edi
	movw	0xe(%ebp), %ax
	movl	0x10(%ebp), %ecx

	cld
	rep
	stosw

	popl	%edi
	popl	%ecx

	popl	%ebp
	ret


.align 4

memset4:
	pushl	%ebp
	movl	%esp, %ebp

	pushl %ecx
	pushl %edi

	movl	0x8(%ebp), %edi
	movl	0xc(%ebp), %eax
	movl	0x10(%ebp), %ecx

	cld
	rep
	stosl

	popl	%edi
	popl	%ecx

	popl	%ebp
	ret


#endif	/* NEWMM */

