.global stext
.global __Exit

stext:
	call main
__Exit:
	call quit
fin:
	jmp fin

