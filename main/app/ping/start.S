.global stext


stext:
	call main
	push %eax
	call exit
fin:
	jmp fin
