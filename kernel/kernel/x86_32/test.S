	.file	"kalloc.c"
	.section	.rodata
	.align 4
.LC0:
	.string	"kalloc_init(): unable to alloc first heap page!"
	.text
.globl kalloc_init
	.type	kalloc_init, @function
kalloc_init:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$40, %esp
	movl	$536870912, heap
	movl	$4096, heap+8
	movl	heap, %eax
	movl	$barbux_pg_dir_addr, %edx
	movl	%eax, 4(%esp)
	movl	%edx, (%esp)
	call	page_alloc
	testl	%eax, %eax
	je	.L2
	movl	$.LC0, (%esp)
	call	panic
.L2:
	movl	heap, %eax
	movl	$12, 8(%esp)
	movl	$0, 4(%esp)
	movl	%eax, (%esp)
	call	memset1
	movl	$1, minfo+656
	movl	heap, %eax
	addl	$4096, %eax
	movl	$barbux_pg_dir_addr, %edx
	movl	$1023, 12(%esp)
	movl	$512, 8(%esp)
	movl	%eax, 4(%esp)
	movl	%edx, (%esp)
	call	pages_add_flags
	movl	$1, -8(%ebp)
	movl	$541065216, -4(%ebp)
	jmp	.L4
.L5:
	movl	-8(%ebp), %eax
	subl	$-128, %eax
	movl	$barbux_pg_dir_addr, %edx
	movl	%eax, 4(%esp)
	movl	%edx, (%esp)
	call	page_table_alloc
	movl	-4(%ebp), %eax
	movl	$barbux_pg_dir_addr, %edx
	movl	$1024, 12(%esp)
	movl	$512, 8(%esp)
	movl	%eax, 4(%esp)
	movl	%edx, (%esp)
	call	pages_add_flags
	leal	-8(%ebp), %eax
	incl	(%eax)
	leal	-4(%ebp), %eax
	addl	$4194304, (%eax)
.L4:
	movl	-8(%ebp), %eax
	cmpl	$3, %eax
	jbe	.L5
	movl	heap, %eax
	movl	%eax, heap+4
	movl	$0, heap+12
	movl	$1, 4(%esp)
	movl	$heap+16, (%esp)
	call	mutex_init
	leave
	ret
	.size	kalloc_init, .-kalloc_init
.globl kalloc
	.type	kalloc, @function
kalloc:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$8, %esp
	movl	$1, 4(%esp)
	movl	8(%ebp), %eax
	movl	%eax, (%esp)
	call	do_kalloc
	leave
	ret
	.size	kalloc, .-kalloc
.globl kzalloc
	.type	kzalloc, @function
kzalloc:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$8, %esp
	movl	$3, 4(%esp)
	movl	8(%ebp), %eax
	movl	%eax, (%esp)
	call	do_kalloc
	leave
	ret
	.size	kzalloc, .-kzalloc
.globl kalloc_mutex
	.type	kalloc_mutex, @function
kalloc_mutex:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$8, %esp
	movl	$0, 4(%esp)
	movl	8(%ebp), %eax
	movl	%eax, (%esp)
	call	do_kalloc
	leave
	ret
	.size	kalloc_mutex, .-kalloc_mutex
.globl kfree
	.type	kfree, @function
kfree:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$8, %esp
	movl	$1, 4(%esp)
	movl	8(%ebp), %eax
	movl	%eax, (%esp)
	call	do_kfree
	leave
	ret
	.size	kfree, .-kfree
.globl kfree_mutex
	.type	kfree_mutex, @function
kfree_mutex:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$8, %esp
	movl	$0, 4(%esp)
	movl	8(%ebp), %eax
	movl	%eax, (%esp)
	call	do_kfree
	leave
	ret
	.size	kfree_mutex, .-kfree_mutex
	.section	.rodata
	.align 4
.LC1:
	.string	"do_kalloc(): unable to increase heap size"
	.text
.globl do_kalloc
	.type	do_kalloc, @function
do_kalloc:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$56, %esp
	movl	8(%ebp), %eax
	addl	$12, %eax
	movl	%eax, 8(%ebp)
	cmpl	$31, 8(%ebp)
	jg	.L19
	movl	$32, 8(%ebp)
.L19:
	movl	8(%ebp), %edx
	decl	%edx
	movl	%edx, %eax
	sarl	$31, %eax
	shrl	$30, %eax
	addl	%edx, %eax
	sarl	$2, %eax
	sall	$2, %eax
	addl	$4, %eax
	movl	%eax, 8(%ebp)
	movl	12(%ebp), %eax
	andl	$1, %eax
	testb	%al, %al
	je	.L21
	movl	heap+16, %eax
	movl	%eax, (%esp)
	call	mutex_lock
.L21:
	movl	8(%ebp), %edx
	movl	heap+12, %eax
	cmpl	%eax, %edx
	jbe	.L23
	movl	heap+4, %eax
	movl	%eax, -20(%ebp)
	jmp	.L25
.L23:
	movl	heap, %eax
	movl	%eax, -20(%ebp)
	jmp	.L26
.L27:
	movl	-20(%ebp), %eax
	movl	8(%eax), %eax
	andl	$1, %eax
	testb	%al, %al
	jne	.L28
	movl	-20(%ebp), %eax
	movl	4(%eax), %eax
	movl	%eax, %edx
	movl	-20(%ebp), %eax
	movl	%edx, %ecx
	subl	%eax, %ecx
	movl	%ecx, %eax
	movl	%eax, -4(%ebp)
	movl	-4(%ebp), %eax
	cmpl	8(%ebp), %eax
	jl	.L28
	movl	8(%ebp), %eax
	addl	$32, %eax
	cmpl	-4(%ebp), %eax
	jge	.L31
	movl	-20(%ebp), %eax
	movl	%eax, %edx
	movl	8(%ebp), %eax
	leal	(%edx,%eax), %eax
	movl	%eax, -16(%ebp)
	movl	-20(%ebp), %eax
	movl	4(%eax), %edx
	movl	-16(%ebp), %eax
	movl	%edx, 4(%eax)
	movl	-16(%ebp), %edx
	movl	-20(%ebp), %eax
	movl	%eax, (%edx)
	movl	-16(%ebp), %eax
	movl	4(%eax), %edx
	movl	-16(%ebp), %eax
	movl	%eax, (%edx)
	movl	-20(%ebp), %edx
	movl	-16(%ebp), %eax
	movl	%eax, 4(%edx)
	movl	-16(%ebp), %eax
	movl	8(%eax), %eax
	movl	%eax, %edx
	andl	$-2, %edx
	movl	-16(%ebp), %eax
	movl	%edx, 8(%eax)
	jmp	.L33
.L31:
	movl	-4(%ebp), %eax
	movl	%eax, 8(%ebp)
.L33:
	movl	-20(%ebp), %eax
	movl	8(%eax), %eax
	movl	%eax, %edx
	orl	$1, %edx
	movl	-20(%ebp), %eax
	movl	%edx, 8(%eax)
	movl	12(%ebp), %eax
	shrl	%eax
	andl	$1, %eax
	testb	%al, %al
	je	.L34
	movl	8(%ebp), %eax
	subl	$12, %eax
	movl	-20(%ebp), %edx
	addl	$12, %edx
	movl	%eax, 8(%esp)
	movl	$0, 4(%esp)
	movl	%edx, (%esp)
	call	memset4
.L34:
	movl	12(%ebp), %eax
	andl	$1, %eax
	testb	%al, %al
	je	.L36
	movl	heap+16, %eax
	movl	%eax, (%esp)
	call	mutex_unlock
.L36:
	movl	-20(%ebp), %eax
	addl	$12, %eax
	movl	%eax, -36(%ebp)
	jmp	.L38
.L28:
	movl	-20(%ebp), %eax
	movl	4(%eax), %eax
	movl	%eax, -20(%ebp)
.L26:
	movl	-20(%ebp), %eax
	movl	4(%eax), %eax
	testl	%eax, %eax
	jne	.L27
.L25:
	movl	-20(%ebp), %eax
	andl	$-4096, %eax
	movl	%eax, -12(%ebp)
	movl	-20(%ebp), %eax
	movl	%eax, %edx
	movl	8(%ebp), %eax
	leal	(%edx,%eax), %eax
	addl	$12, %eax
	andl	$-4096, %eax
	movl	%eax, -8(%ebp)
	jmp	.L50
.L40:
	leal	-12(%ebp), %eax
	addl	$4096, (%eax)
	movl	-12(%ebp), %eax
	movl	$barbux_pg_dir_addr, %edx
	movl	%eax, 4(%esp)
	movl	%edx, (%esp)
	call	page_used
	testl	%eax, %eax
	jne	.L39
	movl	-12(%ebp), %eax
	movl	$barbux_pg_dir_addr, %edx
	movl	%eax, 4(%esp)
	movl	%edx, (%esp)
	call	page_alloc
	testl	%eax, %eax
	je	.L42
	movl	$.LC1, (%esp)
	call	panic
.L42:
	movl	minfo+656, %eax
	incl	%eax
	movl	%eax, minfo+656
.L39:
.L50:
	movl	-12(%ebp), %eax
	cmpl	-8(%ebp), %eax
	jb	.L40
	movl	-20(%ebp), %eax
	movl	%eax, %edx
	movl	8(%ebp), %eax
	leal	(%edx,%eax), %eax
	movl	%eax, -16(%ebp)
	movl	$12, 8(%esp)
	movl	$0, 4(%esp)
	movl	-16(%ebp), %eax
	movl	%eax, (%esp)
	call	memset1
	movl	-16(%ebp), %edx
	movl	-20(%ebp), %eax
	movl	%eax, (%edx)
	movl	-20(%ebp), %edx
	movl	-16(%ebp), %eax
	movl	%eax, 4(%edx)
	movl	-20(%ebp), %eax
	movl	8(%eax), %eax
	movl	%eax, %edx
	orl	$1, %edx
	movl	-20(%ebp), %eax
	movl	%edx, 8(%eax)
	movl	-16(%ebp), %eax
	movl	%eax, heap+4
	movl	12(%ebp), %eax
	shrl	%eax
	andl	$1, %eax
	testb	%al, %al
	je	.L45
	movl	8(%ebp), %eax
	subl	$12, %eax
	movl	-20(%ebp), %edx
	addl	$12, %edx
	movl	%eax, 8(%esp)
	movl	$0, 4(%esp)
	movl	%edx, (%esp)
	call	memset4
.L45:
	movl	12(%ebp), %eax
	andl	$1, %eax
	testb	%al, %al
	je	.L47
	movl	heap+16, %eax
	movl	%eax, (%esp)
	call	mutex_unlock
.L47:
	movl	-20(%ebp), %ecx
	addl	$12, %ecx
	movl	%ecx, -36(%ebp)
.L38:
	movl	-36(%ebp), %eax
	leave
	ret
	.size	do_kalloc, .-do_kalloc
	.section	.rodata
	.align 4
.LC2:
	.string	"do_kree(): memory area unused according to kalloc header"
	.text
.globl do_kfree
	.type	do_kfree, @function
do_kfree:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$24, %esp
	movl	8(%ebp), %eax
	subl	$12, %eax
	movl	%eax, -8(%ebp)
	movl	12(%ebp), %eax
	andl	$1, %eax
	testb	%al, %al
	je	.L52
	movl	heap+16, %eax
	movl	%eax, (%esp)
	call	mutex_lock
.L52:
	movl	-8(%ebp), %eax
	movl	8(%eax), %eax
	andl	$1, %eax
	testl	%eax, %eax
	jne	.L54
	movl	$.LC2, (%esp)
	call	panic
.L54:
	movl	-8(%ebp), %eax
	movl	8(%eax), %eax
	movl	%eax, %edx
	andl	$-2, %edx
	movl	-8(%ebp), %eax
	movl	%edx, 8(%eax)
	movl	-8(%ebp), %eax
	movl	4(%eax), %eax
	movl	%eax, %edx
	movl	-8(%ebp), %eax
	movl	%edx, %ecx
	subl	%eax, %ecx
	movl	%ecx, %eax
	sarl	$2, %eax
	imull	$-1431655765, %eax, %eax
	movl	%eax, -4(%ebp)
	movl	-8(%ebp), %eax
	movl	(%eax), %eax
	testl	%eax, %eax
	je	.L56
	movl	-8(%ebp), %eax
	movl	(%eax), %eax
	movl	8(%eax), %eax
	andl	$1, %eax
	testl	%eax, %eax
	jne	.L56
	movl	-8(%ebp), %edx
	movl	-8(%ebp), %eax
	movl	(%eax), %eax
	movl	%edx, %ecx
	subl	%eax, %ecx
	movl	%ecx, %eax
	sarl	$2, %eax
	imull	$-1431655765, %eax, %eax
	movl	%eax, %edx
	leal	-4(%ebp), %eax
	addl	%edx, (%eax)
	movl	-8(%ebp), %eax
	movl	(%eax), %edx
	movl	-8(%ebp), %eax
	movl	4(%eax), %eax
	movl	%eax, 4(%edx)
	movl	-8(%ebp), %eax
	movl	4(%eax), %eax
	testl	%eax, %eax
	je	.L59
	movl	-8(%ebp), %eax
	movl	4(%eax), %edx
	movl	-8(%ebp), %eax
	movl	(%eax), %eax
	movl	%eax, (%edx)
.L59:
	movl	-8(%ebp), %eax
	movl	(%eax), %eax
	movl	%eax, -8(%ebp)
.L56:
	movl	-8(%ebp), %eax
	movl	4(%eax), %eax
	testl	%eax, %eax
	je	.L61
	movl	-8(%ebp), %eax
	movl	4(%eax), %eax
	movl	8(%eax), %eax
	andl	$1, %eax
	testl	%eax, %eax
	jne	.L61
	movl	-8(%ebp), %eax
	movl	4(%eax), %eax
	movl	4(%eax), %eax
	testl	%eax, %eax
	je	.L61
	movl	-8(%ebp), %eax
	movl	4(%eax), %eax
	movl	%eax, %edx
	movl	-8(%ebp), %eax
	movl	%edx, %ecx
	subl	%eax, %ecx
	movl	%ecx, %eax
	sarl	$2, %eax
	imull	$-1431655765, %eax, %eax
	movl	%eax, %edx
	leal	-4(%ebp), %eax
	addl	%edx, (%eax)
	movl	-8(%ebp), %eax
	movl	4(%eax), %eax
	movl	4(%eax), %edx
	movl	-8(%ebp), %eax
	movl	%edx, 4(%eax)
	movl	-8(%ebp), %eax
	movl	4(%eax), %edx
	movl	-8(%ebp), %eax
	movl	%eax, (%edx)
.L61:
	movl	-4(%ebp), %edx
	movl	heap+12, %eax
	cmpl	%eax, %edx
	jbe	.L65
	movl	-4(%ebp), %eax
	movl	%eax, heap+12
.L65:
	movl	12(%ebp), %eax
	andl	$1, %eax
	testb	%al, %al
	je	.L69
	movl	heap+16, %eax
	movl	%eax, (%esp)
	call	mutex_unlock
.L69:
	leave
	ret
	.size	do_kfree, .-do_kfree
	.comm	heap,20,4
	.ident	"GCC: (GNU) 4.0.3 20060212 (prerelease) (Debian 4.0.2-9)"
	.section	.note.GNU-stack,"",@progbits
