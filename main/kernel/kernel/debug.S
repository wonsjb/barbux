/* $Id: debug.S,v 1.2 2006/10/08 22:22:50 rmp91 Exp $
 * 
 * Low-level assembly routines for kernel debugging
 *
 */

/* void *get_ebp (void) */
.globl get_ebp

.align 4

get_ebp:
	movl %ebp, %eax
	ret

