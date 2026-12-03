#![no_std]
#![no_main]

use barbux_libb::console::getchar;
use barbux_libb::println;
use barbux_libb::process::sleep;

barbux_libb::entry!(main);

fn main() -> i32 {
    println!("Compteur (q pour quitter)");
    for i in 0..5000 {
        println!("{}", i);
        if unsafe { getchar(0) } as u8 == b'q' {
            return 0;
        }
        unsafe {
            sleep(1);
        }
        if unsafe { getchar(0) } as u8 == b'q' {
            return 0;
        }
    }
    0
}
