/* $Id: debug.S,v 1.1 2008/03/23 05:26:52 barbux Exp $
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

