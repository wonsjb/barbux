/* $Id: memset.S,v 1.6 2004/07/01 09:21:40 rmp91 Exp $
 *
 * Low-level assembly routines for fast memory setting
 *
 */

#include <mem.h>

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
	movb	0xc(%ebp), %al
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
	movw	0xc(%ebp), %ax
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


#ifdef NEWMM

.globl pg_table_linear_fill
.globl pg_table_linear_or
.globl pg_table_linear_and
.globl pg_get_cr3
.globl set_cr3
.globl flush_tlb

.align 4

pg_table_linear_fill:
	pushl %ebp
	movl %esp, %ebp

	pushl %ecx
	pushl %edi
	pushl %ebx
	
	movl 0x10(%ebp), %eax
	andl $0xfff, %eax	# Only first 12 bits counts

	movl 0xc(%ebp), %ebx
	andl $0xfffff000, %ebx	# Mask 20 high bits

	orl %ebx, %eax

	movl 0x14(%ebp), %ecx	# Count

	movl 0x8(%ebp), %edi

	cld

1:	
	stosl
	addl $PAGE_SIZE, %eax
	loop 1b


	popl %ebx
	popl %edi
	popl %ecx
	
	popl %ebp

	ret


.align 4

pg_table_linear_or:
	pushl	%ebp
	movl	%esp, %ebp

	pushl	%ecx
	pushl	%edi

	movl	0x8(%ebp), %edi
	movl	0xc(%ebp), %eax
	movl	0x10(%ebp), %ecx

1:
	orl	%eax, (%edi)
	addl	$4, %edi
	loop 	1b

	popl	%edi
	popl	%ecx

	popl	%ebp
	ret


.align 4

pg_table_linear_and:
	pushl	%ebp
	movl	%esp, %ebp

	pushl	%ecx
	pushl	%edi

	movl	0x8(%ebp), %edi
	movl	0xc(%ebp), %eax
	movl	0x10(%ebp), %ecx

1:
	andl	%eax, (%edi)
	addl	$4, %edi
	loop 	1b

	popl	%edi
	popl	%ecx

	popl	%ebp
	ret


.align 4

pg_get_cr3:
	movl %cr3, %eax
	ret

.align 4

set_cr3:
	movl 0x4(%esp), %eax
	movl %eax, %cr3
	ret

.align 4

flush_tlb:
	movl %cr3, %eax
	movl %eax, %cr3
	ret

#endif

