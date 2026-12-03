use crate::attr::A_REVERSE;
use crate::wins::{stdscr, stdwin, wrefresh};
use crate::{ERR, OK};

pub fn beep() -> i32 {
    flash()
}

fn flash_reverse_screen() {
    unsafe {
        let w = stdwin();
        if w.is_null() || (*w).cons.is_null() {
            return;
        }
        for i in 0..(*w).len {
            let pxl = (*w).cons.add(i);
            (*pxl).attr ^= A_REVERSE;
        }
    }
}

pub fn flash() -> i32 {
    if stdscr().is_null() {
        return ERR;
    }
    flash_reverse_screen();
    wrefresh(stdscr());
    flash_reverse_screen();
    wrefresh(stdscr());
    OK
}
