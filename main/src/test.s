	.file	"test.c"
	.text
.globl mafont
	.type	mafont,@function
mafont:
	pushl	%ebp
	movl	%esp, %ebp
	nop
.L2:
	jmp	.L2
.Lfe1:
	.size	mafont,.Lfe1-mafont
	.ident	"GCC: (GNU) 3.2.2"
