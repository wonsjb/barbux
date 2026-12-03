use core::ffi::c_int;

use crate::drivers::console::printk;
use crate::drivers::net::netcore::decode_paquet;
use crate::ffi::EthDev;

unsafe extern "C" fn lo_block_output(dev: *mut EthDev, count: c_int, buf: *const u8) -> c_int {
    unsafe {
        decode_paquet(dev, buf as *mut u8, count);
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn init_lo(dev: *mut EthDev) {
    unsafe {
        printk(c"Configuring localhost net device\n".as_ptr());
        (*dev).write = Some(lo_block_output);
        (*dev).mac.a0 = 0;
        (*dev).mac.a1 = 0;
        (*dev).mac.a2 = 0;
        (*dev).mac.a3 = 0;
        (*dev).mac.a4 = 0;
        (*dev).mac.a5 = 0;
    }
}
