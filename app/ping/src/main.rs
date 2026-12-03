#![no_std]
#![no_main]

use barbux_libb::net::netraw;
use barbux_libb::println;

barbux_libb::entry!(main);

fn main() -> i32 {
    println!("Ping...");
    let rc = unsafe { netraw(0, c"Ping...\n".as_ptr(), 5) };
    println!("netraw returned {}", rc);
    0
}
