#![no_std]
#![no_main]

use core::ffi::c_char;

use barbux_libb::console::{getchar, keymap};
use barbux_libb::file::{close, open, read, O_RDONLY};
use barbux_libb::println;

mod keymap;

use keymap::KeymapScanner;

barbux_libb::entry!(main);

fn parse_file(path: *const c_char, min: &mut [u8; 128], maj: &mut [u8; 128], altg: &mut [u8; 128]) -> bool {
    let f = unsafe { open(path, O_RDONLY) };
    if f < 0 {
        println!("Ouverture impossible ({})", f);
        return false;
    }

    let mut scanner = KeymapScanner::new();
    let mut buf = [0u8; 512];
    loop {
        let n = unsafe { read(f, buf.as_mut_ptr() as *mut c_char, buf.len() as i32) };
        if n <= 0 {
            scanner.finish(min, maj, altg);
            break;
        }
        let chunk_len = (n as usize).min(buf.len());
        if !scanner.feed(&buf[..chunk_len], min, maj, altg) {
            break;
        }
    }

    unsafe {
        close(f);
    }
    true
}

fn main() -> i32 {
    let mut min = [0u8; 128];
    let mut maj = [0u8; 128];
    let mut altg = [0u8; 128];

    println!("Choix du clavier :");
    println!("1. fr-latin1");
    println!("2. us-latin1");

    let choix = unsafe { getchar(1) } as u8;
    let path = match choix {
        b'1' => c"/floppy/latin1.fr".as_ptr(),
        b'2' => c"/floppy/latin1.us".as_ptr(),
        _ => {
            println!("Choix incorrect");
            return -2;
        }
    };

    if !parse_file(path, &mut min, &mut maj, &mut altg) {
        return -1;
    }

    unsafe {
        keymap(
            min.as_ptr() as *const c_char,
            maj.as_ptr() as *const c_char,
            altg.as_ptr() as *const c_char,
        );
    }
    println!("Keymap chargee");
    0
}
