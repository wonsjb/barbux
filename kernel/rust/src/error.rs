use core::ffi::{c_char, c_int};

use crate::scheduler::current;

#[unsafe(no_mangle)]
pub static mut string_erreur: [c_char; 500] = [0; 500];

unsafe fn copy_bounded_cstr(dst: *mut c_char, src: *const c_char, max_bytes: usize) {
    if dst.is_null() || src.is_null() || max_bytes == 0 {
        return;
    }
    let mut i = 0;
    unsafe {
        while i < max_bytes - 1 {
            let ch = *src.add(i);
            *dst.add(i) = ch;
            if ch == 0 {
                return;
            }
            i += 1;
        }
        *dst.add(max_bytes - 1) = 0;
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn get_erreur(dest: *mut c_char, _pid: c_int) {
    unsafe {
        copy_bounded_cstr(dest, (&raw const string_erreur) as *const c_char, 500);
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn put_erreur(src: *const c_char, _pid: c_int) {
    unsafe {
        copy_bounded_cstr((&raw mut string_erreur) as *mut c_char, src, 500);
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn error(errnum: c_int, _fmt: *const c_char) {
    unsafe {
        if !current.is_null() {
            (*current)._errno = errnum;
        }
    }
}
