use core::ffi::{c_char, c_int};
use core::fmt;
use core::ptr;

use crate::fichier::File;
use crate::file::{ioctl, read, write, BLOCK, NOBLOCK};
use crate::string::puts;
use crate::syscall::{sys_console_create, sys_getconsole, sys_keymap, sys_setxy};

#[unsafe(no_mangle)]
pub static mut __stdin: File = File {
    buffer: ptr::null_mut(),
    taille: 0,
    offset_global: 0,
    offset_relatif: 0,
    fichier: 0,
};

#[unsafe(no_mangle)]
pub static mut __stdout: File = File {
    buffer: ptr::null_mut(),
    taille: 0,
    offset_global: 0,
    offset_relatif: 0,
    fichier: 1,
};

#[unsafe(no_mangle)]
pub static mut __stderr: File = File {
    buffer: ptr::null_mut(),
    taille: 0,
    offset_global: 0,
    offset_relatif: 0,
    fichier: 2,
};

#[unsafe(no_mangle)]
pub static mut stdin: *mut File = &raw mut __stdin;

#[unsafe(no_mangle)]
pub static mut stdout: *mut File = &raw mut __stdout;

#[unsafe(no_mangle)]
pub static mut stderr: *mut File = &raw mut __stderr;

#[unsafe(no_mangle)]
pub unsafe extern "C" fn putchar(c: c_char) {
    unsafe {
        write(1, &raw const c, 1);
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn getc() -> c_char {
    unsafe { getchar(1) }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn getchar(block: c_int) -> c_char {
    let mut c: c_char = 0;
    unsafe {
        if block != 0 {
            ioctl(0, BLOCK, ptr::null_mut());
        } else {
            ioctl(0, NOBLOCK, ptr::null_mut());
        }
        read(0, &raw mut c, 1);
    }
    c
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn console_create() -> c_int {
    unsafe { sys_console_create() }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn setxy(x: c_int, y: c_int) -> c_int {
    unsafe { sys_setxy(x, y) }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn getconsole() -> c_int {
    unsafe { sys_getconsole() }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn writestring(data: *const c_char, nb: c_int) -> c_int {
    unsafe { write(1, data, nb) }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn clear() {
    unsafe {
        puts(c"\x1b\x07".as_ptr());
        for i in 0..25 {
            setxy(0, i);
            for _ in 0..80 {
                putchar(b' ' as c_char);
            }
        }
        setxy(0, 0);
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn isatty(desc: c_int) -> c_int {
    if (0..=2).contains(&desc) {
        1
    } else {
        0
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn keymap(
    min: *const c_char,
    maj: *const c_char,
    altg: *const c_char,
) -> c_int {
    unsafe { sys_keymap(min, maj, altg) }
}

pub struct ConsoleWriter;

impl fmt::Write for ConsoleWriter {
    fn write_str(&mut self, s: &str) -> fmt::Result {
        unsafe {
            write(1, s.as_ptr() as *const c_char, s.len() as c_int);
        }
        Ok(())
    }
}
