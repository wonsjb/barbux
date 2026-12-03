use core::ffi::c_int;

#[unsafe(no_mangle)]
pub static mut errno: c_int = 0;
