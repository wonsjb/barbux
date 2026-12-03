use barbux_libb::console::getc;

use crate::move_ops::wmove;
use crate::wins::{stdscr, Window};
use crate::{ERR, OK};

const KEY_QUEUE_MAX_LEN: usize = 128;

static mut KEY_QUEUE: [i32; KEY_QUEUE_MAX_LEN] = [0; KEY_QUEUE_MAX_LEN];
static mut KEY_CUR: i32 = -1;

pub fn getch() -> i32 {
    wgetch(stdscr())
}

pub fn wgetch(_win: *mut Window) -> i32 {
    unsafe {
        if KEY_CUR >= 0 {
            let ch = KEY_QUEUE[KEY_CUR as usize];
            KEY_CUR -= 1;
            return ch;
        }
        (getc() as u8) as i32
    }
}

pub fn mvgetch(y: i32, x: i32) -> i32 {
    mvwgetch(stdscr(), y, x)
}

pub fn mvwgetch(win: *mut Window, y: i32, x: i32) -> i32 {
    if wmove(win, y, x) != OK {
        return ERR;
    }
    wgetch(win)
}

pub fn ungetch(ch: i32) -> i32 {
    unsafe {
        if KEY_CUR >= (KEY_QUEUE_MAX_LEN as i32) - 1 {
            return ERR;
        }
        KEY_CUR += 1;
        KEY_QUEUE[KEY_CUR as usize] = ch;
    }
    OK
}

pub fn has_key(_ch: i32) -> i32 {
    ERR
}
