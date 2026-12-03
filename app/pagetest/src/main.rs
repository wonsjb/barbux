#![no_std]
#![no_main]

use core::ffi::c_void;
use core::ptr;

use barbux_libb::console::getchar;
use barbux_libb::mem::{page_alloc, page_free};
use barbux_libb::println;

barbux_libb::entry!(main);

fn main() -> i32 {
    println!("Test d'allocation de memoire (Entree pour continuer, q pour quitter)");

    let base: usize = 0x9000_0000;
    let mut addr: usize = base;

    loop {
        let alloc_res = unsafe { page_alloc(addr as *mut c_void) } as usize;
        println!("Page allouee en 0x{:08x}: 0x{:08x}", alloc_res, addr);
        if alloc_res < 0x1000 && alloc_res != 2 {
            println!("Echec allocation page");
            break;
        }

        println!("On ecrit ici!!");
        let p = addr as *mut i32;
        unsafe {
            ptr::write_volatile(p, 0x7);
            println!("0x{:08x}, 0x{:x}", addr, ptr::read_volatile(p));
            ptr::write_volatile(p, 0x9);
            println!("0x{:08x}, 0x{}", addr, ptr::read_volatile(p));
        }

        addr += 0x1000;
        let ch = unsafe { getchar(1) } as u8;
        if ch == b'q' {
            break;
        }
    }

    let mut cur = base;
    while cur < addr {
        unsafe {
            page_free(cur as *mut c_void);
        }
        cur += 0x1000;
    }
    0
}
