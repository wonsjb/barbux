/* $Id: cpuid.S,v 1.1 2008/03/23 05:26:52 barbux Exp $
 *
 * Low-level function for CPU identification
 *
 */

.globl do_cpuid
.globl cpuid_probe


#define AC_BITMASK	0x40000
#define ID_BITMASK	0x200000
#define AC_ID_BITMASK	0x240000


/* void do_cpuid (uint32_t fn, uint32_t res[4]) */
.align 4

do_cpuid:
	pushl %ebp
	movl %esp, %ebp

	pushl %ebx
	pushl %ecx
	pushl %edx
	pushl %edi

	movl 0x8(%ebp), %eax
	cpuid

	movl 0xc(%ebp), %edi
	
	cld
	stosl
	movl %ebx, %eax
	stosl
	movl %ecx, %eax
	stosl
	movl %edx, %eax
	stosl

	popl %edi
	popl %edx
	popl %ecx
	popl %ebx

	popl %ebp

	ret


/* int cpuid_probe (void) */
/* Result: 1 => 386
	   2 => 486 w/o cpuid
	   3 => 486 or higher with cpuid
*/

.align 4

cpuid_probe:
	pushl %ebx

	pushfl
	movl (%esp), %eax

	# Try to turn on AC bit
	orl $AC_BITMASK, %eax
	pushl %eax
	popfl

	# Look at the result
	pushfl
	popl %ebx

	xorl %ebx, %eax
	jnz is386	# Bit not set => 386
	

	# Try to turn on ID bit
	movl (%esp), %eax
	orl $ID_BITMASK, %eax
	pushl %eax
	popfl

	# Look at the result
	pushfl
	popl %ebx

	xorl %ebx, %eax
	jnz is486	# Bit not set => 486 w/o cpuid
		
	movl $5, %eax	# Doesn't means it's a 586. Will be overriden by cpuid infos
	jmp 1f

is386:
	movl $3, %eax
	jmp 1f

is486:
	movl $4, %eax
	
1:
	popfl
	popl %ebx

	ret

