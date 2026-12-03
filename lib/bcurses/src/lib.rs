#![no_std]
#![allow(dead_code)]

pub mod addch;
pub mod addstr;
pub mod attr;
pub mod beep;
pub mod color;
pub mod color_logic;
pub mod getch;
pub mod inopts;
pub mod kernel;
pub mod move_ops;
pub mod wins;

pub const OK: i32 = 0;
pub const ERR: i32 = -1;

pub use addch::{
    addch, echochar, mvaddch, mvwaddch, waddch, wechochar, ACS_BBSS, ACS_BLOCK, ACS_BOARD,
    ACS_BSBS, ACS_BSSB, ACS_BSSS, ACS_BTEE, ACS_BULLET, ACS_CKBOARD, ACS_DARROW, ACS_DEGREE,
    ACS_DIAMOND, ACS_GEQUAL, ACS_HLINE, ACS_LANTERN, ACS_LARROW, ACS_LEQUAL, ACS_LLCORNER,
    ACS_LRCORNER, ACS_LTEE, ACS_NEQUAL, ACS_PI, ACS_PLMINUS, ACS_PLUS, ACS_RARROW, ACS_RTEE,
    ACS_S1, ACS_S3, ACS_S7, ACS_S9, ACS_SBBS, ACS_SBSB, ACS_SBSS, ACS_SSBB, ACS_SSBS, ACS_SSSB,
    ACS_SSSS, ACS_STERLING, ACS_TTEE, ACS_UARROW, ACS_ULCORNER, ACS_URCORNER, ACS_VLINE,
};
pub use addstr::{
    addnstr, addstr, mvaddnstr, mvaddstr, mvwaddnstr, mvwaddstr, waddnstr, waddstr,
};
pub use attr::{
    attr_get, attr_off, attr_on, attr_set, attroff, attron, attrset, chgat, color_set, mvchgat,
    mvwchgat, standend, standout, wattr_get, wattr_off, wattr_on, wattr_set, wattroff, wattron,
    wattrset, wchgat, wcolor_set, wstandend, wstandout, A_ALTCHARSET, A_BLINK, A_BOLD, A_CHARTEXT,
    A_DIM, A_INVIS, A_NORMAL, A_PROTECT, A_REVERSE, A_STANDOUT, A_UNDERLINE,
};
pub use beep::{beep, flash};
pub use color::{
    can_change_color, color_content, color_pair, has_colors, init_color, init_pair, pair_content,
    start_color, COLOR_BLACK, COLOR_BLUE, COLOR_CYAN, COLOR_GREEN, COLOR_MAGENTA, COLOR_RED,
    COLOR_WHITE, COLOR_YELLOW,
};
pub use getch::{getch, has_key, mvgetch, mvwgetch, ungetch, wgetch};
pub use inopts::{
    echo, keypad, noecho, noraw, raw, KEY_A1, KEY_A3, KEY_B2, KEY_BACKSPACE, KEY_BEG, KEY_BREAK,
    KEY_BTAB, KEY_C1, KEY_C3, KEY_CANCEL, KEY_CATAB, KEY_CLEAR, KEY_CLOSE, KEY_CODE_YES,
    KEY_COMMAND, KEY_COPY, KEY_CREATE, KEY_CTAB, KEY_DC, KEY_DL, KEY_DOWN, KEY_EIC, KEY_END,
    KEY_ENTER, KEY_EOL, KEY_EOS, KEY_EVENT, KEY_EXIT, KEY_F0, KEY_FIND, KEY_HELP, KEY_HOME,
    KEY_IC, KEY_IL, KEY_LEFT, KEY_LL, KEY_MARK, KEY_MAX, KEY_MESSAGE, KEY_MIN, KEY_MOUSE,
    KEY_MOVE, KEY_NEXT, KEY_NPAGE, KEY_OPEN, KEY_OPTIONS, KEY_PPAGE, KEY_PREVIOUS, KEY_PRINT,
    KEY_REDO, KEY_REFERENCE, KEY_REFRESH, KEY_REPLACE, KEY_RESET, KEY_RESIZE, KEY_RESTART,
    KEY_RESUME, KEY_RIGHT, KEY_SAVE, KEY_SBEG, KEY_SCANCEL, KEY_SCOMMAND, KEY_SCOPY, KEY_SCREATE,
    KEY_SDC, KEY_SDL, KEY_SELECT, KEY_SEND, KEY_SEOL, KEY_SEXIT, KEY_SF, KEY_SFIND, KEY_SHELP,
    KEY_SHOME, KEY_SIC, KEY_SLEFT, KEY_SMESSAGE, KEY_SMOVE, KEY_SNEXT, KEY_SOPTIONS,
    KEY_SPREVIOUS, KEY_SPRINT, KEY_SR, KEY_SREDO, KEY_SREPLACE, KEY_SRESET, KEY_SRIGHT, KEY_SRSUME,
    KEY_SSAVE, KEY_SSUSPEND, KEY_STAB, KEY_SUNDO, KEY_SUSPEND, KEY_UNDO, KEY_UP,
};
pub use kernel::curs_set;
pub use move_ops::{move_cur, wmove};
pub use wins::{
    cols, doupdate, endwin, getmaxyx, initscr, isendwin, lines, refresh, stdscr, stdwin,
    wnoutrefresh, wrefresh, Pxl, Win, Window,
};
