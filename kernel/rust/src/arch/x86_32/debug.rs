use core::arch::global_asm;

global_asm!(
    r#"
    .text
    .globl get_ebp

    .align 4
get_ebp:
    movl %ebp, %eax
    ret
    "#,
    options(att_syntax)
);
