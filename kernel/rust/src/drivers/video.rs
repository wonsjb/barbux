use core::ffi::{c_char, c_int};
use core::ptr;

use crate::arch::x86_32::outb;

const VIDEO_ADDR: usize = 0xb8000;

#[unsafe(no_mangle)]
pub static mut video: *mut c_char = VIDEO_ADDR as *mut c_char;

static mut EARLY_VIDMEM: *mut u8 = ptr::null_mut();
static mut EARLY_COL: c_int = 0;

#[unsafe(no_mangle)]
pub unsafe extern "C" fn init_video() {
    unsafe {
        outb(0x0a, 0x3d4);
        outb(0, 0x3d5);
        outb(0x0b, 0x3d4);
        outb(13, 0x3d5);
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn clear() {
    let vid = VIDEO_ADDR as *mut u8;
    let mut i = 0;
    unsafe {
        while i < 2000 {
            ptr::write_volatile(vid.add(i + i), b' ');
            ptr::write_volatile(vid.add(i + i + 1), 0x07);
            i += 1;
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn copy2video(buffer: *mut c_char, couleur: *mut c_char) {
    let vid = VIDEO_ADDR as *mut u8;
    let buf = buffer as *const u8;
    let col = couleur as *const u8;
    let mut i = 0;
    unsafe {
        if col.is_null() {
            while i < 2000 {
                ptr::write_volatile(vid.add(i + i), *buf.add(i));
                i += 1;
            }
        } else {
            while i < 2000 {
                ptr::write_volatile(vid.add(i + i), *buf.add(i));
                ptr::write_volatile(vid.add(1 + i + i), *col.add(i));
                i += 1;
            }
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn printxy(c: c_char, x: c_int, y: c_int, color: c_char) {
    let vid = VIDEO_ADDR as *mut u8;
    let idx = ((y * 80 + x) * 2) as usize;
    unsafe {
        ptr::write_volatile(vid.add(idx), c as u8);
        ptr::write_volatile(vid.add(idx + 1), color as u8);
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn cursorxy(x: c_int, y: c_int) {
    let s = ((x - 1) + (y - 1) * 80) as i16 as u16;
    unsafe {
        outb(0x0e, 0x3d4);
        outb(((s >> 8) & 0xff) as u8, 0x3d5);
        outb(0x0f, 0x3d4);
        outb((s & 0xff) as u8, 0x3d5);
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn early_console_init() {
    unsafe {
        clear();
        EARLY_VIDMEM = VIDEO_ADDR as *mut u8;
        EARLY_COL = 0;
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn early_print(str_ptr: *const c_char) {
    let mut s = str_ptr as *const u8;
    unsafe {
        while *s != 0 {
            let ch = *s;
            if ch == b'\n' {
                while EARLY_COL < 80 {
                    ptr::write_volatile(EARLY_VIDMEM, b' ');
                    EARLY_VIDMEM = EARLY_VIDMEM.add(1);
                    ptr::write_volatile(EARLY_VIDMEM, 0x07);
                    EARLY_VIDMEM = EARLY_VIDMEM.add(1);
                    EARLY_COL += 1;
                }
                EARLY_COL = 0;
            } else {
                ptr::write_volatile(EARLY_VIDMEM, ch);
                EARLY_VIDMEM = EARLY_VIDMEM.add(1);
                ptr::write_volatile(EARLY_VIDMEM, 0x07);
                EARLY_VIDMEM = EARLY_VIDMEM.add(1);
                EARLY_COL += 1;
                if EARLY_COL == 80 {
                    EARLY_COL = 0;
                }
            }
            s = s.add(1);
        }
    }
}
