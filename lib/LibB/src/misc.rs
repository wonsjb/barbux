use core::ffi::c_int;

use crate::syscall::{sys_gettime, sys_uptime};

#[unsafe(no_mangle)]
pub unsafe extern "C" fn gettime() -> c_int {
    unsafe { sys_gettime() }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn uptime() -> c_int {
    unsafe { sys_uptime() }
}
