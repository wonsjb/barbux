# $Id: bootstrap.S,v 1.4 2006/09/26 01:35:40 rmp91 Exp $
#
# Paging bootstrapping code for BVM
#

#define ASM 1
#include <multiboot.h>
#include <paging.h>

.text
.globl _start, pg_dir, pg0

_start:
    jmp babo

multiboot_eax:
.long 0
multiboot_ebx:
.long 0

/* Align 32 bits boundary. */
.align 4
/* Multiboot header. */
multiboot_header:
/* magic */
.long MULTIBOOT_HEADER_MAGIC
/* flags */
.long MULTIBOOT_HEADER_FLAGS
/* checksum */
.long -(MULTIBOOT_HEADER_MAGIC + MULTIBOOT_HEADER_FLAGS)

babo:
	cli
	cld

	# save multiboot params
	movl %eax, multiboot_eax
	movl %ebx, multiboot_ebx

	# Set stack
	movl $bootstrap_stack, %eax
	subl $4,%eax
	movl %eax,%esp
	xorl %ebp,%ebp
	
	movl $pg_dir,%eax
	pushl %eax
	movl multiboot_ebx,%eax
	pushl %eax
	movl multiboot_eax,%eax
	pushl %eax
	call bootstrap
	movl %eax, %esi
	
	# Pages tables are ready, activate paging
	movl $pg_dir,%eax
	movl %eax,%cr3
	movl %cr0,%eax
	orl $0x80000000,%eax
	movl %eax,%cr0
	jmp trampoline
	
trampoline:
	# To the kernel!
	movl multiboot_eax,%eax
	movl multiboot_ebx,%ebx
	jmp *%esi

.org 0x1000
pg_dir:
.space 4096
pg0:
.space (NBT_TABLES * 4096)
.space (NBT_STACK_PAGES * 4096)
bootstrap_stack:

