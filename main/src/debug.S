/* $Id: debug.S,v 1.1 2004/06/29 09:02:12 rmp91 Exp $
 * 
 * Low-level assembly routines for kernel debugging
 *
 */


/* void build_call_trace (void **trace, int count, void *ebp) */
.globl build_call_trace

.align 4

build_call_trace:
	pushl %ebp
	movl %esp, %ebp
	
	pushl %ecx
	pushl %esi
	pushl %edi

	movl 0x8(%ebp), %edi
	movl 0xc(%ebp), %ecx
	movl 0x10(%ebp), %esi

	
	cld

build_loop:
	cmpl $0x0, %esi
	je end
	movl 0x4(%esi), %eax
	stosl
	movl (%esi), %esi
	loop build_loop

end:

	popl %edi
	popl %esi
	popl %ecx

	popl %ebp
	ret


/* void *get_ebp (void) */
.globl get_ebp

.align 4

get_ebp:
	movl %ebp, %eax
	ret

