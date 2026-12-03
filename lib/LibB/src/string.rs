use core::ffi::{c_char, c_int};
use core::ptr;

use crate::console::writestring;

pub const MAX_LEN: usize = 1000;

#[unsafe(no_mangle)]
pub unsafe extern "C" fn stringnlen(n: c_int, s: *const c_char) -> c_int {
    if n <= 0 || s.is_null() {
        return 0;
    }
    unsafe {
        for i in 0..(n as usize) {
            if *s.add(i) == 0 {
                return i as c_int;
            }
        }
    }
    n
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn strcpy(dest: *mut c_char, src: *const c_char) -> c_int {
    if dest.is_null() || src.is_null() {
        return 0;
    }
    let mut i: usize = 0;
    unsafe {
        while i < MAX_LEN {
            let ch = *src.add(i);
            *dest.add(i) = ch;
            if ch == 0 {
                break;
            }
            i += 1;
        }
    }
    i as c_int
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn strcopy(dest: *mut c_char, src: *const c_char) -> c_int {
    unsafe { strcpy(dest, src) }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn strncmp(c1: *const c_char, c2: *const c_char, max: c_int) -> c_int {
    if max <= 0 {
        return 0;
    }
    unsafe {
        for i in 0..(max as usize) {
            let a = *c1.add(i) as u8;
            let b = *c2.add(i) as u8;
            if a < b {
                return -1;
            }
            if a > b {
                return 1;
            }
            if a == 0 {
                return 0;
            }
        }
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn stringncmp(c1: *const c_char, c2: *const c_char, max: c_int) -> c_int {
    if max <= 0 {
        return 0;
    }
    unsafe {
        for i in 0..(max as usize) {
            let a = *c1.add(i);
            let b = *c2.add(i);
            if a != b {
                return 0;
            }
            if a == 0 {
                return 1;
            }
        }
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn strcmp(c1: *const c_char, c2: *const c_char) -> c_int {
    let mut i = 0;
    unsafe {
        loop {
            let a = *c1.add(i) as u8;
            let b = *c2.add(i) as u8;
            if a < b {
                return -1;
            }
            if a > b {
                return 1;
            }
            if a == 0 {
                return 0;
            }
            i += 1;
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn puts(s: *const c_char) {
    unsafe {
        writestring(s, stringnlen(255, s));
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn stringcat(str1: *mut c_char, str2: *const c_char) {
    unsafe {
        let s = stringnlen(255, str1) as usize;
        let len2 = stringnlen(255, str2) as usize;
        for i in 0..=len2 {
            *str1.add(s + i) = *str2.add(i);
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn crypt(s: *mut c_char) {
    const CODES: &[u8; 52] = b"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ";
    let mut copystr: [i8; 16] = [27, 0, 17, 1, 20, 23, 42, 20, 11, 4, 25, 26, 31, 14, 13, 3];
    unsafe {
        let len = stringnlen(16, s) as usize;
        for _ in 0..29 {
            for j in 0..len {
                let prod = (copystr[j] as c_int).wrapping_mul(*s.add(j) as c_int);
                copystr[j] = (prod % 52) as i8;
            }
        }
        for i in 0..len {
            let idx = copystr[i].rem_euclid(52) as usize;
            *s.add(i) = CODES[idx] as c_char;
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn strchr(s: *const c_char, c: c_int) -> *mut c_char {
    if s.is_null() {
        return ptr::null_mut();
    }
    let target = c as c_char;
    let mut p = s;
    unsafe {
        while *p != 0 {
            if *p == target {
                return p as *mut c_char;
            }
            p = p.add(1);
        }
    }
    ptr::null_mut()
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn strrchr(s: *const c_char, c: c_int) -> *mut c_char {
    if s.is_null() {
        return ptr::null_mut();
    }
    let target = c as c_char;
    unsafe {
        let len = strlen(s) as isize;
        let mut i = len;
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
#[allow(suspicious_runtime_symbol_definitions)]
pub unsafe extern "C" fn strlen(s: *const c_char) -> c_int {
    if s.is_null() {
        return 0;
    }
    let mut ret: c_int = 0;
    unsafe {
        while *s.add(ret as usize) != 0 {
            ret += 1;
        }
    }
    ret
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn strncpy(dst: *mut c_char, src: *const c_char, len: c_int) -> c_int {
    if dst.is_null() || src.is_null() || len <= 0 {
        return 0;
    }
    unsafe {
        for i in 0..(len as usize) {
            *dst.add(i) = *src.add(i);
        }
    }
    len
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn strstr(a: *const c_char, b: *const c_char) -> *mut c_char {
    if a.is_null() || b.is_null() {
        return ptr::null_mut();
    }
    unsafe {
        if *b == 0 {
            return a as *mut c_char;
        }
        let mut tmp = a;
        while *tmp != 0 {
            if *tmp == *b {
                let mut i = 0;
                while *b.add(i) != 0 && *tmp.add(i) == *b.add(i) {
                    i += 1;
                }
                if *b.add(i) == 0 {
                    return tmp as *mut c_char;
                }
            }
            tmp = tmp.add(1);
        }
    }
    ptr::null_mut()
}
