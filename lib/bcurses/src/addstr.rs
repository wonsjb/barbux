use crate::move_ops::wmove;
use crate::wins::{stdscr, Win, Window};
use crate::{ERR, OK};

pub fn addstr(s: impl AsRef<[u8]>) -> i32 {
    waddbytes(stdscr(), s.as_ref(), -1)
}

pub fn waddstr(win: *mut Window, s: impl AsRef<[u8]>) -> i32 {
    waddbytes(win, s.as_ref(), -1)
}

pub fn mvaddstr(y: i32, x: i32, s: impl AsRef<[u8]>) -> i32 {
    mvwaddbytes(stdscr(), y, x, s.as_ref(), -1)
}

pub fn mvwaddstr(win: *mut Window, y: i32, x: i32, s: impl AsRef<[u8]>) -> i32 {
    mvwaddbytes(win, y, x, s.as_ref(), -1)
}

pub fn addnstr(s: impl AsRef<[u8]>, n: i32) -> i32 {
    waddbytes(stdscr(), s.as_ref(), n)
}

pub fn waddnstr(win: *mut Window, s: impl AsRef<[u8]>, n: i32) -> i32 {
    waddbytes(win, s.as_ref(), n)
}

pub fn mvaddnstr(y: i32, x: i32, s: impl AsRef<[u8]>, n: i32) -> i32 {
    mvwaddbytes(stdscr(), y, x, s.as_ref(), n)
}

pub fn mvwaddnstr(win: *mut Window, y: i32, x: i32, s: impl AsRef<[u8]>, n: i32) -> i32 {
    mvwaddbytes(win, y, x, s.as_ref(), n)
}

fn mvwaddbytes(win: *mut Window, y: i32, x: i32, s: &[u8], n: i32) -> i32 {
    if wmove(win, y, x) != OK {
        return ERR;
    }
    waddbytes(win, s, n)
}

fn write_cell(w: &mut Win, shift: usize, ch: u8) {
    let idx = shift + (w.w.cur_x as usize);
    if idx < w.len {
        unsafe {
            let pxl = w.cons.add(idx);
            (*pxl).c = ch;
            (*pxl).color = w.cur_color;
            (*pxl).attr = w.cur_attr;
        }
    }
    w.w.cur_x += 1;
}

fn waddbytes(win: *mut Window, s: &[u8], n: i32) -> i32 {
    if win.is_null() {
        return ERR;
    }
    unsafe {
        let w = &mut *(win as *mut Win);
        if w.cons.is_null() || w.w.cur_y < 0 || w.w.cur_y >= w.w.max_y || w.w.cur_x < 0 {
            return OK;
        }
        let max_x = w.w.max_x;
        let shift = (w.w.cur_y as usize) * (max_x as usize);
        let mut rem = if n < 0 { usize::MAX } else { n as usize };
        for &b in s {
            if b == 0 || rem == 0 || w.w.cur_x >= max_x {
                break;
            }
            if b == b'\t' {
                let target = (w.w.cur_x + 8 - (w.w.cur_x % 8)).min(max_x);
                while w.w.cur_x < target {
                    write_cell(w, shift, b' ');
                }
            } else {
                write_cell(w, shift, b);
            }
            rem -= 1;
        }
    }
    OK
}
