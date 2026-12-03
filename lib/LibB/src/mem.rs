use core::arch::global_asm;
use core::ffi::{c_char, c_int, c_void};

use crate::syscall::{sys_getmemalloc, sys_page_alloc, sys_page_free, sys_page_partage};

global_asm!(
    r#"
    .text
    .globl memcpy
    .globl memset
    .globl memmove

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
    pub fn memcpy(dest: *mut c_void, src: *const c_void, n: usize) -> *mut c_void;
    pub fn memset(s: *mut c_void, c: c_int, n: usize) -> *mut c_void;
    pub fn memmove(dest: *mut c_void, src: *const c_void, n: usize) -> *mut c_void;
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn memcopy(
    dest: *mut c_char,
    src: *const c_char,
    size: c_int,
) -> c_int {
    if size <= 0 {
        return 0;
    }
    unsafe {
        memcpy(dest as *mut c_void, src as *const c_void, size as usize);
    }
    size
}

#[unsafe(no_mangle)]
#[allow(suspicious_runtime_symbol_definitions)]
pub unsafe extern "C" fn memcmp(c1: *const u8, c2: *const u8, max: usize) -> c_int {
    unsafe {
        for i in 0..max {
            let a = *c1.add(i);
            let b = *c2.add(i);
            if a != b {
                return (a as c_int) - (b as c_int);
            }
        }
    }
    0
}

#[unsafe(no_mangle)]
#[allow(suspicious_runtime_symbol_definitions)]
pub unsafe extern "C" fn bcmp(s1: *const u8, s2: *const u8, n: usize) -> c_int {
    unsafe { memcmp(s1, s2, n) }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn page_alloc(dest: *mut c_void) -> *mut c_void {
    unsafe { sys_page_alloc(dest) }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn page_partage(clef: *mut c_void, dest: *mut c_void) -> *mut c_void {
    unsafe { sys_page_partage(clef, dest) }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn getmemalloc() -> c_int {
    unsafe { sys_getmemalloc() }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn page_free(dest: *mut c_void) -> c_int {
    unsafe { sys_page_free(dest) }
}
