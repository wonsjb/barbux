use core::ffi::{c_char, c_int, c_void};
use core::ptr;

use crate::klib::mem::memcpy;
use crate::mm::kalloc::kalloc;

#[unsafe(no_mangle)]
#[allow(suspicious_runtime_symbol_definitions)]
pub unsafe extern "C" fn strlen(a: *const c_char) -> c_int {
    if a.is_null() {
        return 0;
    }
    let mut i: c_int = 0;
    unsafe {
        while *a.add(i as usize) != 0 {
            i += 1;
        }
    }
    i
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn strchr(s: *const c_char, c: c_int) -> *mut c_char {
    if s.is_null() {
        return ptr::null_mut();
    }
    unsafe {
        let size = strlen(s);
        let target = c as c_char;
        let mut i = 0;
        while i < size {
            if *s.add(i as usize) == target {
                return s.add(i as usize) as *mut c_char;
            }
            i += 1;
        }
    }
    ptr::null_mut()
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn strrchr(s: *const c_char, c: c_int) -> *mut c_char {
    if s.is_null() {
        return ptr::null_mut();
    }
    unsafe {
        let size = strlen(s);
        let target = c as c_char;
        let mut i = size - 1;
        while i >= 0 {
            if *s.add(i as usize) == target {
                return s.add(i as usize) as *mut c_char;
            }
            i -= 1;
        }
    }
    ptr::null_mut()
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn strdup(s: *const c_char) -> *mut c_char {
    if s.is_null() {
        return ptr::null_mut();
    }
    unsafe {
        let size = strlen(s) as usize;
        let ret = kalloc((size + 1) as c_int) as *mut c_char;
        if ret.is_null() {
            return ptr::null_mut();
        }
        memcpy(ret as *mut c_void, s as *const c_void, size + 1);
        ret
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn strndup(s: *const c_char, n: usize) -> *mut c_char {
    if s.is_null() {
        return ptr::null_mut();
    }
    unsafe {
        let mut size = strlen(s) as usize;
        if size > n {
            size = n;
        }
        let ret = kalloc((size + 1) as c_int) as *mut c_char;
        if ret.is_null() {
            return ptr::null_mut();
        }
        memcpy(ret as *mut c_void, s as *const c_void, size);
        *ret.add(size) = 0;
        ret
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn utf16_to_utf8(
    mut dest: *mut u8,
    mut src: *const u16,
    mut size: usize,
) -> *mut u8 {
    let mut code_high: u32 = 0;

    unsafe {
        while size > 0 {
            size -= 1;
            let mut code = *src as u32;
            src = src.add(1);

            if code_high != 0 {
                if (0xDC00..=0xDFFF).contains(&code) {
                    code = ((code_high - 0xD800) << 12) + (code - 0xDC00) + 0x10000;
                    *dest = ((code >> 18) | 0xF0) as u8;
                    dest = dest.add(1);
                    *dest = (((code >> 12) & 0x3F) | 0x80) as u8;
                    dest = dest.add(1);
                    *dest = (((code >> 6) & 0x3F) | 0x80) as u8;
                    dest = dest.add(1);
                    *dest = ((code & 0x3F) | 0x80) as u8;
                    dest = dest.add(1);
                } else {
                    *dest = b'?';
                    dest = dest.add(1);
                }
                code_high = 0;
            } else if code <= 0x007F {
                *dest = code as u8;
                dest = dest.add(1);
            } else if code <= 0x07FF {
                *dest = ((code >> 6) | 0xC0) as u8;
                dest = dest.add(1);
                *dest = ((code & 0x3F) | 0x80) as u8;
                dest = dest.add(1);
            } else if (0xD800..=0xDBFF).contains(&code) {
                code_high = code;
            } else if (0xDC00..=0xDFFF).contains(&code) {
                *dest = b'?';
                dest = dest.add(1);
            } else {
                *dest = ((code >> 12) | 0xE0) as u8;
                dest = dest.add(1);
                *dest = (((code >> 6) & 0x3F) | 0x80) as u8;
                dest = dest.add(1);
                *dest = ((code & 0x3F) | 0x80) as u8;
                dest = dest.add(1);
            }
        }
    }

    dest
}
