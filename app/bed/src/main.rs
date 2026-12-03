#![no_std]
#![no_main]

mod event;
mod file;
mod layout;
mod print;
mod sl;

use barbux_bcurses::{
    curs_set, endwin, getmaxyx, init_pair, initscr, keypad, noecho, raw, refresh, start_color,
    stdscr, COLOR_BLACK, COLOR_BLUE, COLOR_CYAN, COLOR_GREEN, COLOR_WHITE,
};
use barbux_libb::println;

use sl::StatusLine;

barbux_libb::entry!(main);

pub const VERSION: &str = "0.0.2";

fn main() -> i32 {
    start_color();
    let scr = initscr();
    if scr.is_null() {
        println!("bed: initscr failed");
        return 1;
    }
    raw();
    noecho();
    curs_set(0);
    keypad(stdscr(), true);

    let (max_y, max_x) = getmaxyx(stdscr());
    if max_y < 25 || max_x < 80 {
        endwin();
        println!("{}x{} < 80x25 :(", max_x, max_y);
        return 1;
    }

    init_pair(1, COLOR_CYAN, COLOR_BLACK);
    init_pair(2, COLOR_BLUE, COLOR_BLACK);
    init_pair(3, COLOR_WHITE, COLOR_GREEN);

    let mut status = StatusLine::new();
    status.draw();
    status.center_str("bed 0.0.2");
    print::print_logo();
    refresh();

    event::event_loop(&mut status);

    print::clear_scr();
    curs_set(1);
    endwin();
    0
}
