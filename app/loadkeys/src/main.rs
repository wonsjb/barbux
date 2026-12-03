#![no_std]
#![no_main]

use core::ffi::c_char;

use barbux_libb::console::{getchar, keymap};
use barbux_libb::file::{close, open, read, write, O_RDONLY};
use barbux_libb::println;

barbux_libb::entry!(main);

fn main() -> i32 {
    let mut min = [0 as c_char; 128];
    let mut maj = [0 as c_char; 128];
    let mut altg = [0 as c_char; 128];
    let mut sep: c_char = 0;

    unsafe {
        write(1, c"Choix du clavier\n".as_ptr(), 17);
        write(1, c"1. AZERTY\n".as_ptr(), 10);
        write(1, c"2. QWERTY\n".as_ptr(), 10);
    }

    let choix = unsafe { getchar(1) } as u8;
    let (path, label) = match choix {
        b'1' => (c"/floppy/azerty".as_ptr(), "AZERTY"),
        b'2' => (c"/floppy/qwerty".as_ptr(), "QWERTY"),
        _ => {
            println!("Choix incorrect");
            return -2;
        }
    };

    let f = unsafe { open(path, O_RDONLY) };
    if f < 0 {
        println!("Ouverture impossible ({})", f);
        return -1;
    }

    unsafe {
        read(f, min.as_mut_ptr(), 128);
        read(f, &raw mut sep, 1);
        read(f, maj.as_mut_ptr(), 128);
        read(f, &raw mut sep, 1);
        read(f, altg.as_mut_ptr(), 128);
        read(f, &raw mut sep, 1);
        close(f);
        keymap(min.as_ptr(), maj.as_ptr(), altg.as_ptr());
    }

    println!("{}", label);
    0
}
