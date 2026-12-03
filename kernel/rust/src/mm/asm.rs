use core::arch::global_asm;
use core::ffi::{c_int, c_void};

global_asm!(
    r#"
    .text
    .globl pg_table_linear_fill
    .globl pg_table_linear_or
    .globl pg_table_linear_and
    .globl flush_one_tlb
    .globl flush_all_tlb
    .globl flush_pge_tlb

    .align 4
pg_table_linear_fill:
    pushl %ebp
    movl %esp, %ebp

    pushl %ecx
    pushl %edi
    pushl %ebx

    movl 0x10(%ebp), %eax
    andl $0xfff, %eax

    movl 0xc(%ebp), %ebx
    andl $0xfffff000, %ebx

    orl %ebx, %eax

    movl 0x14(%ebp), %ecx
    movl 0x8(%ebp), %edi

    cld
1:
    stosl
    addl $4096, %eax
    loop 1b

    popl %ebx
    popl %edi
    popl %ecx

    popl %ebp
    ret

    .align 4
pg_table_linear_or:
    pushl %ebp
    movl %esp, %ebp

    pushl %ecx
    pushl %edi

    movl 0x8(%ebp), %edi
    movl 0xc(%ebp), %eax
    movl 0x10(%ebp), %ecx

1:
    orl %eax, (%edi)
    addl $4, %edi
    loop 1b

    popl %edi
    popl %ecx

    popl %ebp
    ret

    .align 4
pg_table_linear_and:
    pushl %ebp
    movl %esp, %ebp

    pushl %ecx
    pushl %edi

    movl 0x8(%ebp), %edi
    movl 0xc(%ebp), %eax
    movl 0x10(%ebp), %ecx

1:
    andl %eax, (%edi)
    addl $4, %edi
    loop 1b

    popl %edi
    popl %ecx

    popl %ebp
    ret

    .align 4
flush_one_tlb:
    movl 0x4(%esp), %eax
    invlpg (%eax)
    ret

    .align 4
flush_all_tlb:
    movl %cr3, %eax
    movl %eax, %cr3
    ret

    .align 4
flush_pge_tlb:
    pushl $0x000080
    call cr4_feat_disable
    call flush_all_tlb
    call cr4_feat_enable
    addl $4, %esp
    ret
    "#,
    options(att_syntax)
);

unsafe extern "C" {
    pub fn pg_table_linear_fill(table: *mut u32, phys_addr: *mut c_void, flags: c_int, count: c_int);
    pub fn pg_table_linear_or(table: *mut u32, flags: u32, count: c_int);
    pub fn pg_table_linear_and(table: *mut u32, flags: u32, count: c_int);
    pub fn flush_one_tlb(page: *mut c_void);
    pub fn flush_all_tlb();
    pub fn flush_pge_tlb();
}
