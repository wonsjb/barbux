use core::arch::global_asm;
use core::ffi::{c_int, c_void};

global_asm!(
    r#"
    .text
    .globl memset1
    .globl memset2
    .globl memset4
    .globl memcpy
    .globl memset
    .globl memmove

    .align 4
memset1:
    pushl %ebp
    movl %esp, %ebp
    pushl %ecx
    pushl %edi

    movl 0x8(%ebp), %edi
    movb 0xc(%ebp), %al
    movl 0x10(%ebp), %ecx
    testl %ecx, %ecx
    jle 1f

    cld
    rep
    stosb
1:
    movl 0x8(%ebp), %eax
    popl %edi
    popl %ecx
    popl %ebp
    ret

    .align 4
memset2:
    pushl %ebp
    movl %esp, %ebp
    pushl %ecx
    pushl %edi

    movl 0x8(%ebp), %edi
    movw 0xc(%ebp), %ax
    movl 0x10(%ebp), %ecx
    testl %ecx, %ecx
    jle 1f

    cld
    rep
    stosw
1:
    movl 0x8(%ebp), %eax
    popl %edi
    popl %ecx
    popl %ebp
    ret

    .align 4
memset4:
    pushl %ebp
    movl %esp, %ebp
    pushl %ecx
    pushl %edi

    movl 0x8(%ebp), %edi
    movl 0xc(%ebp), %eax
    movl 0x10(%ebp), %ecx
    testl %ecx, %ecx
    jle 1f

    cld
    rep
    stosl
1:
    movl 0x8(%ebp), %eax
    popl %edi
    popl %ecx
    popl %ebp
    ret

    .align 4
memcpy:
    pushl %ebp
    movl %esp, %ebp
    pushl %ecx
    pushl %esi
    pushl %edi

    movl 0x8(%ebp), %edi
    movl 0xc(%ebp), %esi
    movl 0x10(%ebp), %ecx
    testl %ecx, %ecx
    jz 1f
    cmpl %esi, %edi
    je 1f

    cld
    rep
    movsb
1:
    movl 0x8(%ebp), %eax
    popl %edi
    popl %esi
    popl %ecx
    popl %ebp
    ret

    .align 4
memset:
    pushl %ebp
    movl %esp, %ebp
    pushl %ecx
    pushl %edi

    movl 0x8(%ebp), %edi
    movb 0xc(%ebp), %al
    movl 0x10(%ebp), %ecx
    testl %ecx, %ecx
    jz 1f

    cld
    rep
    stosb
1:
    movl 0x8(%ebp), %eax
    popl %edi
    popl %ecx
    popl %ebp
    ret

    .align 4
memmove:
    pushl %ebp
    movl %esp, %ebp
    pushl %ecx
    pushl %esi
    pushl %edi

    movl 0x8(%ebp), %edi
    movl 0xc(%ebp), %esi
    movl 0x10(%ebp), %ecx
    testl %ecx, %ecx
    jz 2f
    cmpl %esi, %edi
    je 2f
    jb 1f

    addl %ecx, %edi
    decl %edi
    addl %ecx, %esi
    decl %esi
    std
    rep
    movsb
    cld
    jmp 2f
1:
    cld
    rep
    movsb
2:
    movl 0x8(%ebp), %eax
    popl %edi
    popl %esi
    popl %ecx
    popl %ebp
    ret
    "#,
    options(att_syntax)
);

#[allow(suspicious_runtime_symbol_definitions)]
unsafe extern "C" {
    pub fn memset1(dst: *mut c_void, val: u8, count: c_int) -> *mut c_void;
    pub fn memset2(dst: *mut c_void, val: u16, count: c_int) -> *mut c_void;
    pub fn memset4(dst: *mut c_void, val: u32, count: c_int) -> *mut c_void;
    pub fn memcpy(dest: *mut c_void, src: *const c_void, n: usize) -> *mut c_void;
    pub fn memset(s: *mut c_void, c: c_int, n: usize) -> *mut c_void;
    pub fn memmove(dest: *mut u8, src: *const u8, n: usize) -> *mut u8;
}

#[unsafe(no_mangle)]
#[allow(suspicious_runtime_symbol_definitions)]
pub unsafe extern "C" fn memcmp(s1: *const u8, s2: *const u8, n: usize) -> i32 {
    let mut i = 0;
    unsafe {
        while i < n {
            let a = *s1.add(i);
            let b = *s2.add(i);
            if a != b {
                return (a as i32) - (b as i32);
            }
            i += 1;
        }
    }
    0
}

#[unsafe(no_mangle)]
#[allow(suspicious_runtime_symbol_definitions)]
pub unsafe extern "C" fn bcmp(s1: *const u8, s2: *const u8, n: usize) -> i32 {
    unsafe { memcmp(s1, s2, n) }
}
