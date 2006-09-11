# $Id: bootstrap.S,v 1.3 2006/09/11 18:06:22 barbux Exp $
#
# Kernel bootstrapping code
#

#ifdef MM_NG
#include <paging.h>

.code32
.text

.globl bootstrap

bootstrap:

	cld
	cli


	# Reload registers
	movl $0x18,%eax
	movw %ax,%ds
	movw %ax,%es
	movw %ax,%fs
	movw %ax,%gs
	movw %ax,%ss
	
	# Set stack
	movl $0x50000,%eax
	movl %eax,%esp
	movl %eax,%ebp
	
	# Create a temporary page table
	pushl $BOOTSTRAP_PAGES
	pushl $0x5
	pushl $0x0
	movl $BOOTSTRAP_TABLE, %esi
	pushl %esi
	call pg_table_linear_fill
	addl $0x10, %esp

	movl $BOOTSTRAP_PAGES, %eax
	pushl %eax
	shll $12, %eax
	pushl $0x5
	pushl %eax
	movl %esi, %ebx
	addl $4096, %esi
	pushl %esi
	call pg_table_linear_fill
	addl $0x10, %esp
	movl %ebx, %esi
	
	movl $KERNEL_PG_DIR, %edi
	movl %edi, %edx
	movl $KERNEL_OFFSET, %eax
	shrl $20, %eax		# Shift to directory offset
	addl %eax, %edi

	movl %esi, %eax
	orl $5, %eax
	stosl

	movl %eax, %ebx
	addl $4096, %eax
	stosl

	movl %ebx, %eax
	movl %edx, %edi
	stosl

	# Load page directory address
	movl %edx, %cr3

	movl %cr0, %eax
	orl $0x80000000, %eax	# PG bit
	movl %eax, %cr0


	jmp (KERNEL_OFFSET + 0x10400)

/* FIXME: This is the same code as lib/memset.S */
	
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
	addl $4096, %eax
	loop 1b


	popl %ebx
	popl %edi
	popl %ecx
	
	popl %ebp

	ret


#endif	/* MM_NG */

