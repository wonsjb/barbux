#![no_std]
#![no_main]

use barbux_libb::console::getconsole;
use barbux_libb::process::exec;

barbux_libb::entry!(main);

fn main() -> i32 {
    loop {
        unsafe {
            exec(c"/floppy/shell".as_ptr(), getconsole(), 1);
        }
    }
}
