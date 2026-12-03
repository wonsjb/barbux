use crate::color::color_pair;
use crate::color_logic::{ATTR_BLINK, ATTR_BOLD, ATTR_INVIS, ATTR_REVERSE};
use crate::move_ops::wmove;
use crate::wins::{stdscr, Win, Window};
use crate::{ERR, OK};

pub const A_NORMAL: i16 = 0;
pub const A_STANDOUT: i16 = 1 << 0;
pub const A_UNDERLINE: i16 = 1 << 1;
pub const A_REVERSE: i16 = ATTR_REVERSE;
pub const A_BLINK: i16 = ATTR_BLINK;
pub const A_DIM: i16 = 1 << 4;
pub const A_BOLD: i16 = ATTR_BOLD;
pub const A_PROTECT: i16 = 1 << 6;
pub const A_INVIS: i16 = ATTR_INVIS;
pub const A_ALTCHARSET: i16 = 1 << 8;
pub const A_CHARTEXT: i16 = 1 << 9;

pub fn attroff(attrs: i16) -> i32 {
    wattroff(stdscr(), attrs)
}

pub fn attron(attrs: i16) -> i32 {
    wattron(stdscr(), attrs)
}

pub fn attrset(attrs: i16) -> i32 {
    wattrset(stdscr(), attrs)
}

pub fn color_set(pair: i16) -> i32 {
    wcolor_set(stdscr(), pair)
}

pub fn standend() -> i32 {
    wstandend(stdscr())
}

pub fn standout() -> i32 {
    wstandout(stdscr())
}

pub fn attr_get(attrs: &mut i16, pair: &mut i16) -> i32 {
    wattr_get(stdscr(), attrs, pair)
}

pub fn attr_off(attrs: i16) -> i32 {
    wattr_off(stdscr(), attrs)
}

pub fn attr_on(attrs: i16) -> i32 {
    wattr_on(stdscr(), attrs)
}

pub fn attr_set(attrs: i16, pair: i16) -> i32 {
    wattr_set(stdscr(), attrs, pair)
}

pub fn wattr_off(win: *mut Window, attrs: i16) -> i32 {
    wattroff(win, attrs)
}

pub fn wattr_on(win: *mut Window, attrs: i16) -> i32 {
    wattron(win, attrs)
}

pub fn wattroff(win: *mut Window, attrs: i16) -> i32 {
    if win.is_null() {
        return ERR;
    }
    unsafe {
        let w = &mut *(win as *mut Win);
        w.cur_attr &= !attrs;
    }
    OK
}

pub fn wattron(win: *mut Window, attrs: i16) -> i32 {
    if win.is_null() {
        return ERR;
    }
    unsafe {
        let w = &mut *(win as *mut Win);
        w.cur_attr |= attrs;
    }
    OK
}

pub fn wattrset(win: *mut Window, attrs: i16) -> i32 {
    if win.is_null() {
        return ERR;
    }
    unsafe {
        let w = &mut *(win as *mut Win);
        w.cur_attr = attrs;
    }
    OK
}

pub fn wcolor_set(win: *mut Window, pair: i16) -> i32 {
    if win.is_null() {
        return ERR;
    }
    unsafe {
        let w = &mut *(win as *mut Win);
        w.cur_color = color_pair(pair as i32);
        w.cur_pair = pair;
    }
    OK
}

pub fn wstandend(win: *mut Window) -> i32 {
    wattrset(win, A_NORMAL)
}

pub fn wstandout(win: *mut Window) -> i32 {
    wattron(win, A_STANDOUT)
}

pub fn wattr_get(win: *mut Window, attrs: &mut i16, pair: &mut i16) -> i32 {
    if win.is_null() {
        return ERR;
    }
    unsafe {
        let w = &*(win as *const Win);
        *attrs = w.cur_attr;
        *pair = w.cur_pair;
    }
    OK
}

pub fn wattr_set(win: *mut Window, attrs: i16, pair: i16) -> i32 {
    if wattrset(win, attrs) != OK {
        return ERR;
    }
    wcolor_set(win, pair)
}

pub fn chgat(n: i32, attr: i16, color: i16) -> i32 {
    wchgat(stdscr(), n, attr, color)
}

pub fn wchgat(win: *mut Window, n: i32, attr: i16, color: i16) -> i32 {
    if win.is_null() {
        return ERR;
    }
    unsafe {
        let w = &mut *(win as *mut Win);
        if w.cons.is_null()
            || w.w.cur_y < 0
            || w.w.cur_y >= w.w.max_y
            || w.w.cur_x < 0
            || w.w.cur_x >= w.w.max_x
        {
            return OK;
        }
        let max_cols = (w.w.max_x - w.w.cur_x) as usize;
        let count = if n < 0 {
            max_cols
        } else {
            (n as usize).min(max_cols)
        };
        let shift = (w.w.cur_y as usize) * (w.w.max_x as usize) + (w.w.cur_x as usize);
        let cbyte = color_pair(color as i32);
        for offset in 0..count {
            let idx = shift + offset;
            if idx >= w.len {
                break;
            }
            let pxl = w.cons.add(idx);
            (*pxl).color = cbyte;
            (*pxl).attr = attr;
        }
    }
    OK
}

pub fn mvchgat(y: i32, x: i32, n: i32, attr: i16, color: i16) -> i32 {
    mvwchgat(stdscr(), y, x, n, attr, color)
}

pub fn mvwchgat(win: *mut Window, y: i32, x: i32, n: i32, attr: i16, color: i16) -> i32 {
    if wmove(win, y, x) != OK {
        return ERR;
    }
    wchgat(win, n, attr, color)
}
