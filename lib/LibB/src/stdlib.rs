use core::ffi::c_char;

use crate::string::strlen;
use crate::vsprintf::printf;
use crate::c_long;

#[unsafe(no_mangle)]
pub unsafe extern "C" fn atoi(mut nptr: *const c_char) -> i32 {
    if nptr.is_null() {
        return 0;
    }
    unsafe {
        let mut k: i32 = 0;
        let pos: i32 = if *nptr == b'-' as c_char {
            nptr = nptr.add(1);
            -1
        } else {
            1
        };

        let len = strlen(nptr) as usize;
        for i in 0..len {
            let b = *nptr.add(i) as u8;
            if !b.is_ascii_digit() {
                return 0;
            }
            let d = (b - b'0') as i32;
            k = k.wrapping_mul(10).wrapping_add(d.wrapping_mul(pos));
        }
        k
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn atof(_nptr: *const c_char) -> f64 {
    unsafe {
        printf(c"atof : fonction non implementee\n".as_ptr());
    }
    f64::from_bits(0)
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn atol(_nptr: *const c_char) -> c_long {
    unsafe {
        printf(c"atol : fonction non implementee\n".as_ptr());
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn atoll(_nptr: *const c_char) -> i64 {
    unsafe {
        printf(c"atoll : fonction non implementee\n".as_ptr());
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn atoq(_nptr: *const c_char) -> i64 {
    unsafe {
        printf(c"atoq : fonction non implementee\n".as_ptr());
    }
    0
}
