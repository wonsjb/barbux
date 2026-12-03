use core::arch::global_asm;

global_asm!(
    r#"
    .text
    .globl do_cpuid
    .globl cpuid_probe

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

    .align 4
cpuid_probe:
    pushl %ebx

    pushfl
    movl (%esp), %eax

    orl $0x40000, %eax
    pushl %eax
    popfl

    pushfl
    popl %ebx

    xorl %ebx, %eax
    jnz is386

    movl (%esp), %eax
    orl $0x200000, %eax
    pushl %eax
    popfl

    pushfl
    popl %ebx

    xorl %ebx, %eax
    jnz is486

    movl $5, %eax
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
    "#,
    options(att_syntax)
);
