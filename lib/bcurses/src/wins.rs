use core::ffi::{c_char, c_void};
use core::mem::size_of;
use core::ptr;

use barbux_libb::console::{setxy, writestring};
use barbux_libb::file::{ioctl, write, NOSCROLL, SCROLL};
use barbux_libb::malloc::{free, malloc};

use crate::attr::{A_BLINK, A_BOLD, A_INVIS, A_NORMAL, A_REVERSE};
use crate::color::color_pair;
use crate::{ERR, OK};

#[repr(C)]
#[derive(Copy, Clone)]
pub struct Window {
    pub num: i32,
    pub cur_x: i32,
    pub cur_y: i32,
    pub max_x: i32,
    pub max_y: i32,
    pub flags: i32,
    pub height: i32,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct Pxl {
    pub c: u8,
    pub attr: i16,
    pub color: u8,
}

#[repr(C)]
pub struct Win {
    pub w: Window,
    pub cons: *mut Pxl,
    pub cur_color: u8,
    pub cur_attr: i16,
    pub cur_pair: i16,
    pub line: *mut u8,
    pub len: usize,
}

static mut STDSCR: *mut Window = ptr::null_mut();
static mut STDWIN: *mut Win = ptr::null_mut();

pub fn stdscr() -> *mut Window {
    unsafe { STDSCR }
}

pub fn stdwin() -> *mut Win {
    unsafe { STDWIN }
}

pub fn lines() -> i32 {
    unsafe {
        if STDSCR.is_null() {
            0
        } else {
            (*STDSCR).max_y
        }
    }
}

pub fn cols() -> i32 {
    unsafe {
        if STDSCR.is_null() {
            0
        } else {
            (*STDSCR).max_x
        }
    }
}

pub fn getmaxyx(win: *const Window) -> (i32, i32) {
    if win.is_null() {
        return (0, 0);
    }
    unsafe { ((*win).max_y, (*win).max_x) }
}

pub fn initscr() -> *mut Window {
    unsafe {
        let w = malloc(size_of::<Win>()) as *mut Win;
        if w.is_null() {
            return ptr::null_mut();
        }
        let max_x = 80i32;
        let max_y = 25i32;
        let len = (max_x * max_y) as usize;
        let cons = malloc(len * size_of::<Pxl>()) as *mut Pxl;
        if cons.is_null() {
            free(w as *mut c_void);
            return ptr::null_mut();
        }
        let line = malloc(1 + (max_x as usize)) as *mut u8;
        if line.is_null() {
            free(cons as *mut c_void);
            free(w as *mut c_void);
            return ptr::null_mut();
        }

        let default_color = color_pair(0);
        for i in 0..len {
            *cons.add(i) = Pxl {
                c: b' ',
                attr: A_NORMAL,
                color: default_color,
            };
        }
        ptr::write_bytes(line, 0, 1 + (max_x as usize));

        (*w).w = Window {
            num: 0,
            cur_x: 0,
            cur_y: 0,
            max_x,
            max_y,
            flags: 0,
            height: 0,
        };
        (*w).cons = cons;
        (*w).cur_color = default_color;
        (*w).cur_attr = A_NORMAL;
        (*w).cur_pair = 0;
        (*w).line = line;
        (*w).len = len;

        STDWIN = w;
        STDSCR = &raw mut (*w).w;
        ioctl(1, NOSCROLL, ptr::null_mut());
        STDSCR
    }
}

pub fn endwin() -> i32 {
    unsafe {
        if STDWIN.is_null() {
            return ERR;
        }
        let w = STDWIN;
        let max_x = (*w).w.max_x.max(0) as usize;
        let max_y = (*w).w.max_y;
        if !(*w).line.is_null() && max_x > 0 {
            ptr::write_bytes((*w).line, b' ', max_x);
            *(*w).line.add(max_x) = 0;
            let reset = [0x1bu8, 0x07];
            write(1, reset.as_ptr() as *const c_char, 2);
            for y in 0..max_y {
                setxy(1, y + 1);
                writestring((*w).line as *const c_char, max_x as i32);
            }
        }
        setxy(1, 1);
        free((*w).cons as *mut c_void);
        free((*w).line as *mut c_void);
        free(w as *mut c_void);
        STDSCR = ptr::null_mut();
        STDWIN = ptr::null_mut();
        ioctl(1, SCROLL, ptr::null_mut());
    }
    OK
}

pub fn isendwin() -> bool {
    unsafe { STDSCR.is_null() }
}

pub fn refresh() -> i32 {
    wrefresh(stdscr())
}

fn compute_vga_mode(color: u8, attr: i16) -> u8 {
    if (attr & A_INVIS) != 0 {
        return 0;
    }
    let mut mode = color;
    if (attr & A_REVERSE) != 0 {
        let low = mode & 0x0f;
        let high = (mode >> 4) & 0x0f;
        mode = (low << 4) | high;
    }
    if (attr & A_BLINK) != 0 {
        mode |= 0x80;
    }
    if (attr & A_BOLD) != 0 {
        mode |= 0x08;
    }
    mode
}

pub fn wrefresh(win: *mut Window) -> i32 {
    if win.is_null() {
        return ERR;
    }
    unsafe {
        let w = &mut *(win as *mut Win);
        if w.cons.is_null() || w.line.is_null() || w.w.max_x <= 0 {
            return ERR;
        }
        let max_x = w.w.max_x as usize;

        setxy(1, 1);
        let init_esc = [0x1bu8, 0x07];
        write(1, init_esc.as_ptr() as *const c_char, 2);
        let mut cur_mode: u8 = 0x07;

        let mut i = 0usize;
        while i < w.len {
            let first = *w.cons.add(i);
            let mode = compute_vga_mode(first.color, first.attr);
            if mode != cur_mode {
                let esc = [0x1bu8, mode];
                write(1, esc.as_ptr() as *const c_char, 2);
                cur_mode = mode;
            }

            let row_rem = max_x - (i % max_x);
            let max_run = row_rem.min(w.len - i);
            let mut n = 0usize;
            while n < max_run {
                let cell = *w.cons.add(i + n);
                if cell.attr != first.attr || cell.color != first.color {
                    break;
                }
                let ch = match cell.c {
                    0 | b'\n' | 27 | 127 => b' ',
                    other => other,
                };
                *w.line.add(n) = ch;
                n += 1;
            }
            if n > 0 {
                *w.line.add(n) = 0;
                writestring(w.line as *const c_char, n as i32);
                i += n;
            } else {
                i += 1;
            }
        }

        write(1, init_esc.as_ptr() as *const c_char, 2);
        setxy((w.w.cur_x + 1).clamp(1, 80), (w.w.cur_y + 1).clamp(1, 25));
    }
    OK
}

pub fn wnoutrefresh(win: *mut Window) -> i32 {
    wrefresh(win)
}

pub fn doupdate() -> i32 {
    refresh()
}
