use core::ffi::c_int;

use crate::drivers::console::printk;

#[unsafe(no_mangle)]
pub unsafe extern "C" fn new_tcp(_buf: *mut u8, _taille: c_int) -> c_int {
    unsafe {
        printk(c"paquet tcp\n".as_ptr());
    }
    0
}

#[unsafe(no_mangle)]
pub extern "C" fn init_tcp() -> c_int {
    0
}

#[unsafe(no_mangle)]
pub extern "C" fn kill_tcp() -> c_int {
    0
}
