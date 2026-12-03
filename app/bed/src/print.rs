use barbux_bcurses::{lines, mvaddnstr, mvaddstr, mvchgat, refresh, A_BLINK, A_BOLD, A_NORMAL};

pub fn print_logo() {
    mvaddstr(11, 38, "^_^");
    mvaddstr(12, 38, "/|\\");
    mvaddstr(14, 33, "Barbux EDitor");
    mvchgat(14, 33, 13, A_NORMAL, 1);
    mvchgat(14, 33, 1, A_BOLD, 0);
    mvchgat(14, 40, 2, A_BOLD, 0);
    mvchgat(11, 38, 3, A_BLINK, 0);
    mvchgat(12, 38, 3, A_BLINK, 0);
}

pub fn clear_scr() {
    let spaces = [b' '; 80];
    let max_rows = (lines() - 2).max(0);
    for y in 0..max_rows {
        mvaddnstr(y, 0, &spaces, 80);
    }
    refresh();
}
