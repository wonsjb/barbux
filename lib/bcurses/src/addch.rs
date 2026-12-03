use crate::move_ops::wmove;
use crate::wins::{stdscr, Win, Window};
use crate::{ERR, OK};

pub const ACS_ULCORNER: i32 = b'l' as i32;
pub const ACS_LLCORNER: i32 = b'm' as i32;
pub const ACS_URCORNER: i32 = b'k' as i32;
pub const ACS_LRCORNER: i32 = b'j' as i32;
pub const ACS_LTEE: i32 = b't' as i32;
pub const ACS_RTEE: i32 = b'u' as i32;
pub const ACS_BTEE: i32 = b'v' as i32;
pub const ACS_TTEE: i32 = b'w' as i32;
pub const ACS_HLINE: i32 = b'q' as i32;
pub const ACS_VLINE: i32 = b'x' as i32;
pub const ACS_PLUS: i32 = b'n' as i32;
pub const ACS_S1: i32 = b'o' as i32;
pub const ACS_S9: i32 = b's' as i32;
pub const ACS_DIAMOND: i32 = b'`' as i32;
pub const ACS_CKBOARD: i32 = b'a' as i32;
pub const ACS_DEGREE: i32 = b'f' as i32;
pub const ACS_PLMINUS: i32 = b'g' as i32;
pub const ACS_BULLET: i32 = b'~' as i32;
pub const ACS_LARROW: i32 = b',' as i32;
pub const ACS_RARROW: i32 = b'+' as i32;
pub const ACS_DARROW: i32 = b'.' as i32;
pub const ACS_UARROW: i32 = b'-' as i32;
pub const ACS_BOARD: i32 = b'h' as i32;
pub const ACS_LANTERN: i32 = b'i' as i32;
pub const ACS_BLOCK: i32 = b'0' as i32;
pub const ACS_S3: i32 = b'p' as i32;
pub const ACS_S7: i32 = b'r' as i32;
pub const ACS_LEQUAL: i32 = b'y' as i32;
pub const ACS_GEQUAL: i32 = b'z' as i32;
pub const ACS_PI: i32 = b'{' as i32;
pub const ACS_NEQUAL: i32 = b'|' as i32;
pub const ACS_STERLING: i32 = b'}' as i32;

pub const ACS_BSSB: i32 = ACS_ULCORNER;
pub const ACS_SSBB: i32 = ACS_LLCORNER;
pub const ACS_BBSS: i32 = ACS_URCORNER;
pub const ACS_SBBS: i32 = ACS_LRCORNER;
pub const ACS_SBSS: i32 = ACS_RTEE;
pub const ACS_SSSB: i32 = ACS_LTEE;
pub const ACS_SSBS: i32 = ACS_BTEE;
pub const ACS_BSSS: i32 = ACS_TTEE;
pub const ACS_BSBS: i32 = ACS_HLINE;
pub const ACS_SBSB: i32 = ACS_VLINE;
pub const ACS_SSSS: i32 = ACS_PLUS;

pub fn addch(ch: i32) -> i32 {
    waddch(stdscr(), ch)
}

unsafe fn put_cell(w: &mut Win, c: u8) -> i32 {
    unsafe {
        if w.w.cur_y < 0 || w.w.cur_y >= w.w.max_y || w.w.cur_x < 0 {
            return ERR;
        }
        if w.w.cur_x >= w.w.max_x {
            w.w.cur_y += 1;
            w.w.cur_x = 0;
            if w.w.cur_y >= w.w.max_y {
                w.w.cur_y = w.w.max_y;
                return ERR;
            }
        }
        let idx = (w.w.cur_y as usize) * (w.w.max_x as usize) + (w.w.cur_x as usize);
        if idx >= w.len {
            return ERR;
        }
        let pxl = w.cons.add(idx);
        (*pxl).c = c;
        (*pxl).color = w.cur_color;
        (*pxl).attr = w.cur_attr;
        w.w.cur_x += 1;
        if w.w.cur_x >= w.w.max_x {
            w.w.cur_y += 1;
            w.w.cur_x = 0;
            if w.w.cur_y >= w.w.max_y {
                w.w.cur_y = w.w.max_y;
                return ERR;
            }
        }
    }
    OK
}

pub fn waddch(win: *mut Window, ch: i32) -> i32 {
    if win.is_null() {
        return ERR;
    }
    unsafe {
        let w = &mut *(win as *mut Win);
        if w.cons.is_null() {
            return ERR;
        }
        let b = (ch & 0xff) as u8;
        if b == b'\t' {
            let spaces = 8 - (w.w.cur_x.max(0) % 8);
            for _ in 0..spaces {
                if put_cell(w, b' ') != OK {
                    return ERR;
                }
            }
            OK
        } else {
            put_cell(w, b)
        }
    }
}

pub fn mvaddch(y: i32, x: i32, ch: i32) -> i32 {
    mvwaddch(stdscr(), y, x, ch)
}

pub fn mvwaddch(win: *mut Window, y: i32, x: i32, ch: i32) -> i32 {
    if wmove(win, y, x) != OK {
        return ERR;
    }
    waddch(win, ch)
}

pub fn echochar(ch: i32) -> i32 {
    waddch(stdscr(), ch)
}

pub fn wechochar(win: *mut Window, ch: i32) -> i32 {
    waddch(win, ch)
}
