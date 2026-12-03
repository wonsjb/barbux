#![no_std]
#![no_main]

use core::ffi::c_char;

use barbux_libb::file::write;
use barbux_libb::print;

barbux_libb::entry!(main);

fn main() -> i32 {
    print!("Test de couleurs\n");
    for i in 1u8..=254 {
        let seq: [u8; 3] = [0x1b, i, b'f'];
        unsafe {
            write(1, seq.as_ptr() as *const c_char, 3);
        }
    }
    print!("\x1b\x07\n");
    0
}
