/* $Id: asm.S,v 1.1 2004/07/17 21:51:01 rmp91 Exp $
 *
 * Assembly routines for memory managing
 *
 */

.globl pg_table_linear_fill
.globl pg_table_linear_or
.globl pg_table_linear_and
.globl pg_get_cr3
.globl set_cr3
.globl flush_one_tlb
.globl flush_all_tlb
.globl flush_pge_tlb

#include <mem.h>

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


.align 4

flush_one_tlb:
	invlpg 0x4(%esp)
	ret

.align 4

flush_all_tlb:
	movl %cr3, %eax
	movl %eax, %cr3
	ret

#define PGE_BITMASK	0x000080

.align 4

flush_pge_tlb:
	pushl $PGE_BITMASK
	call cr4_feat_disable
	call flush_all_tlb
	call cr4_feat_enable
	addl $4, %esp
	ret

