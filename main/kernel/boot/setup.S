# $Id: setup.S,v 1.1 2006/07/25 20:06:10 rmp91 Exp $

# ce code est efface de 0 a 0x100 pour y metre les 2 TSS
BARBUXSEG 	= 0x1000
SMAP 		= 0x534d4150	# ASCII "SMAP" string
MAX_E820_ENTRIES= 32
REALDATASEG 	= 0x400		# Ecrase par la table des zones de ram

.code16
.text
zero:
	jmp start
chaine:
.ascii "Hum, j'ai un peu plus de place, je vais donc passer en mode protege"
.byte 13,10,0
readsector:
.byte 0x66,0x0,0x0,0x0,0x02,0x2,10,27,0xff,0xfe
dat:
.byte 0,0,0,0,0,0,0
.byte 0,0,0
point:
.byte 46,0
adresse:
.word 0,0

start:
 
	movw $BARBUXSEG, %ax
	movw %ax, %ds
	movw %ax, %es
	movw $chaine, %ax
	call print
	
	
	jmp suite

suite:
	
	movw $BARBUXSEG, %ax
	movw %ax, %ds
	
#	mov ah,#0		# attend une touche
#	int #0x16


	# Save real mode data before switching
	# (Ported from PenCube by RMP)
	# (NOTE: I HATE as86 Assembler)

	# e820 map

	xorl %ebx, %ebx
	movw $4, %di				# FIXME: Use define instead of magic number 
	xorb %cl, µcl				# Counter 
	
e820_bcl:
	pushw %cx
	movw $REALDATASEG, %ax
	movw %ax, %es
	movl $0xe820, %eax	# Interrupt service 0xe820 
	movl $SMAP, %eax	# Memory map 
	movl $20, %ecx		# Entry size (8 + 8 + 4) bytes 
	int $0x15		# Here we go! 
	jc e820_fail		# Failed 
	
	cmpl $SMAP, %eax		# Should return "SMAP" if success 
	jne e820_fail
	
	popw %cx
	cmpb $MAX_E820_ENTRIES, %cl	# Last ? 
	jnl e820_end
	
	incb %cl
	addw $20, %di			# Advance di 

	cmpl $0, %ebx			# EOF ? 
	jne e820_bcl
	jmp e820_end	

e820_fail:
	xorw %cx, %cx

e820_end:
	xorw %di, %di
	xorl %eax, %eax
	movb %cl, %al
	stosl			# Store entries count 

	movw $(MAX_E820_ENTRIES * 20), %di	# Set di points to next field in realmode_data struct 
	addw $4, %di

	# Get e801 ram size
	stc				# BUG
	xorl %ecx, %ecx
	xorl %edx, %edx

e801:
	movw $0xe801, %ax
	int $0x15			# Get it
e801_res:
	jc pic				# Beuh!
	
	cmpw $0, %cx			# Result registers depends on BIOS, check it
	jne e801_cxdx
	cmpw $0, %dx
	jne e801_cxdx
	cmpw $0, %bx
	je e801_cxdx		# No data, save 0 (error)
	movw %ax, %cx
	movw %bx, %dx

e801_cxdx:
	xorl %eax, %eax
	movw %cx, %ax
	cld
	stosl

	movw %dx, %ax
	shll $6, %eax		# 64k units
	stosl


old_meminfo:
	int $0x12
	andl $0x0000ffff, %eax
	stosl

	xorw %ax, %ax
	movb $0x88, %ah
	int $0x15
	andl $0x0000ffff, %eax
	stosl

pic:
	movw $BARBUXSEG, %ax
	movw %ax, %es
	
	xorl %eax, %eax	# Paranoia
	xorl %ebx, %ebx
	xorl %ecx, %ecx
	xorl %edx, %edx
	xorl %esi, %esi
	xorl %edi, %edi 

	cli

	# reprogrammation des interruption
	movb	$0x11, %al				# initialization sequence
	outb	%al, $0x20				# send it to 8259A-1
	call	delay
	outb	%al, $0xa0				# and to 8259A-2
	call	delay
	movb	$0x20, %al				# start of hardware int's (0x20)
	outb	%al, $0x21
	call	delay
	movb	$0x28, %al				# start of hardware int's 2 (0x28)
	outb	%al, $0xa1
	call	delay
	movb	$0x04, %al				# 8259-1 is master
	outb	%al, $0x21
	call	delay
	movb	$0x02, %al				# 8259-2 is slave
	outb	%al, $0xa1
	call	delay
	movb	$0x01, %al				# 8086 mode for both
	outb	%al, $0x21
	call	delay
	outb	%al, $0xA1
	call	delay


	movb $0xff, %al			# Interdit toute interruption
	outb %al, $0xa1
	call delay
	
	movb $0xff, %al	
	outb %al, $0x21
	call delay
	
	
	lidt idt_48
	lgdt gdt_48

	cli

	call empty_8042

	movb	$0xd1, %al					  # command write
	outb	%al, $0x64
	call	empty_8042

	movb	$0xdf, %al					  # A20 on
	outb	%al, $0x60
	call	empty_8042
	
	
	movw $1, %ax			# paf, on passe en mode protegé
	lmsw %ax
	jmp flush_instr

flush_instr:

	xorw	%bx, %bx					# Flag to indicate a boot
	xorl	%esi, %esi					# Pointer to real-mode code
	movw	%cs, %si
	subw	$0x0020, %si
	shll	$4, %esi		

	movw $0x18, %ax
	movw %ax, %ds

	.byte 0x66,0xea	# on passe eip en 32 bits

code32:	
	.long 0x10400
	.word 0x10


	ret





ennd:
jmp ennd

.org 512
gdt:
.word 0,0,0,0
.word 0,0,0,0
.word 0xffff,0,0x9a00,0x00cf   	#0x10 kernel 4GB code at 0x00000000
.word 0xffff,0,0x9200,0x00cf   	#0x18 kernel 4GB data at 0x00000000
.word 0xffff,0,0xfa00,0x00cf   	#0x23 user   4GB code at 0x00000000
.word 0xffff,0,0xf200,0x00cf	#0x2b user   4GB data at 0x00000000
.word 0x0067,0,0x8901,0x0010	#0x30 TSS Systeme
#.word 0x0067,0x0080,0x8b01,0x0010	/* TSS User */
#.quad 0x00cf9a000000ffff  #	  /* 0x10 kernel 4GB code at 0x00000000  */
#.quad 0x00cf92000000ffff  #	  /* 0x18 kernel 4GB data at 0x00000000  */
#.quad 0x00cffa000000ffff  #	  /* 0x23 user   4GB code at 0x00000000  */
#.quad 0x00cff2000000ffff  #	  /* 0x2b user   4GB data at 0x00000000  */
			
idt_48:
.word 0,0,0

gdt_48:
.word 0x0400
.long 0x00010200


delay:
	outb	%al, $0x80
	ret

empty_8042:
	pushl   %ecx
	movl	$100000, %ecx
	
empty_8042_loop:
	decl	%ecx
	jz	empty_8042_end_loop

	call	delay

	inb	$0x64, %al				 ## 8042 status port
	testb	$1, %al					 ## output buffer?
	jz	no_output

	call	delay
	inb	$0x60, %al				 ## read it
	jmp	empty_8042_loop

no_output:
	testb   $2, %al					 ## is input buffer full?
	jnz	empty_8042_loop				 ## yes - loop

empty_8042_end_loop:
	popl	%ecx
	ret






print:
	pushw %ax
	pushw %si
	pushw %bx
	movw  %ax, %si
bcl:
	cmpb $0, (%si)
	je fin
	movb $0x0e, %ah
	movb (%si), %al
	xorb %bl, %bl
	int $0x10
	incw %si
	jmp bcl

fin:

	popw %bx
	popw %si
	popw %ax
	ret

