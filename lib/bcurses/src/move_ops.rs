use crate::wins::{stdscr, Window};
use crate::{ERR, OK};

pub fn move_cur(y: i32, x: i32) -> i32 {
    wmove(stdscr(), y, x)
}

pub fn wmove(win: *mut Window, y: i32, x: i32) -> i32 {
    if win.is_null() {
        return ERR;
    }
    unsafe {
        if y < 0 || x < 0 {
            return ERR;
        }
        if y >= (*win).max_y || x > (*win).max_x {
            return ERR;
        }
        (*win).cur_x = x;
        (*win).cur_y = y;
    }
    OK
}
