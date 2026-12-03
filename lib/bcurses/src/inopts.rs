use core::ptr;

use barbux_libb::file::{ioctl, BLOCK, ECHO, NOBLOCK, NOECHO};

use crate::wins::Window;
use crate::{ERR, OK};

pub const KEY_CODE_YES: i32 = 0o400;
pub const KEY_MIN: i32 = 0o401;
pub const KEY_BREAK: i32 = 0o401;
pub const KEY_DOWN: i32 = 0o402;
pub const KEY_UP: i32 = 0o403;
pub const KEY_LEFT: i32 = 0o404;
pub const KEY_RIGHT: i32 = 0o405;
pub const KEY_HOME: i32 = 0o406;
pub const KEY_BACKSPACE: i32 = 0o407;
pub const KEY_F0: i32 = 0o410;
pub const KEY_DL: i32 = 0o510;
pub const KEY_IL: i32 = 0o511;
pub const KEY_DC: i32 = 0o512;
pub const KEY_IC: i32 = 0o513;
pub const KEY_EIC: i32 = 0o514;
pub const KEY_CLEAR: i32 = 0o515;
pub const KEY_EOS: i32 = 0o516;
pub const KEY_EOL: i32 = 0o517;
pub const KEY_SF: i32 = 0o520;
pub const KEY_SR: i32 = 0o521;
pub const KEY_NPAGE: i32 = 0o522;
pub const KEY_PPAGE: i32 = 0o523;
pub const KEY_STAB: i32 = 0o524;
pub const KEY_CTAB: i32 = 0o525;
pub const KEY_CATAB: i32 = 0o526;
pub const KEY_ENTER: i32 = 0o527;
pub const KEY_SRESET: i32 = 0o530;
pub const KEY_RESET: i32 = 0o531;
pub const KEY_PRINT: i32 = 0o532;
pub const KEY_LL: i32 = 0o533;
pub const KEY_A1: i32 = 0o534;
pub const KEY_A3: i32 = 0o535;
pub const KEY_B2: i32 = 0o536;
pub const KEY_C1: i32 = 0o537;
pub const KEY_C3: i32 = 0o540;
pub const KEY_BTAB: i32 = 0o541;
pub const KEY_BEG: i32 = 0o542;
pub const KEY_CANCEL: i32 = 0o543;
pub const KEY_CLOSE: i32 = 0o544;
pub const KEY_COMMAND: i32 = 0o545;
pub const KEY_COPY: i32 = 0o546;
pub const KEY_CREATE: i32 = 0o547;
pub const KEY_END: i32 = 0o550;
pub const KEY_EXIT: i32 = 0o551;
pub const KEY_FIND: i32 = 0o552;
pub const KEY_HELP: i32 = 0o553;
pub const KEY_MARK: i32 = 0o554;
pub const KEY_MESSAGE: i32 = 0o555;
pub const KEY_MOVE: i32 = 0o556;
pub const KEY_NEXT: i32 = 0o557;
pub const KEY_OPEN: i32 = 0o560;
pub const KEY_OPTIONS: i32 = 0o561;
pub const KEY_PREVIOUS: i32 = 0o562;
pub const KEY_REDO: i32 = 0o563;
pub const KEY_REFERENCE: i32 = 0o564;
pub const KEY_REFRESH: i32 = 0o565;
pub const KEY_REPLACE: i32 = 0o566;
pub const KEY_RESTART: i32 = 0o567;
pub const KEY_RESUME: i32 = 0o570;
pub const KEY_SAVE: i32 = 0o571;
pub const KEY_SBEG: i32 = 0o572;
pub const KEY_SCANCEL: i32 = 0o573;
pub const KEY_SCOMMAND: i32 = 0o574;
pub const KEY_SCOPY: i32 = 0o575;
pub const KEY_SCREATE: i32 = 0o576;
pub const KEY_SDC: i32 = 0o577;
pub const KEY_SDL: i32 = 0o600;
pub const KEY_SELECT: i32 = 0o601;
pub const KEY_SEND: i32 = 0o602;
pub const KEY_SEOL: i32 = 0o603;
pub const KEY_SEXIT: i32 = 0o604;
pub const KEY_SFIND: i32 = 0o605;
pub const KEY_SHELP: i32 = 0o606;
pub const KEY_SHOME: i32 = 0o607;
pub const KEY_SIC: i32 = 0o610;
pub const KEY_SLEFT: i32 = 0o611;
pub const KEY_SMESSAGE: i32 = 0o612;
pub const KEY_SMOVE: i32 = 0o613;
pub const KEY_SNEXT: i32 = 0o614;
pub const KEY_SOPTIONS: i32 = 0o615;
pub const KEY_SPREVIOUS: i32 = 0o616;
pub const KEY_SPRINT: i32 = 0o617;
pub const KEY_SREDO: i32 = 0o620;
pub const KEY_SREPLACE: i32 = 0o621;
pub const KEY_SRIGHT: i32 = 0o622;
pub const KEY_SRSUME: i32 = 0o623;
pub const KEY_SSAVE: i32 = 0o624;
pub const KEY_SSUSPEND: i32 = 0o625;
pub const KEY_SUNDO: i32 = 0o626;
pub const KEY_SUSPEND: i32 = 0o627;
pub const KEY_UNDO: i32 = 0o630;
pub const KEY_MOUSE: i32 = 0o631;
pub const KEY_RESIZE: i32 = 0o632;
pub const KEY_EVENT: i32 = 0o633;
pub const KEY_MAX: i32 = 0o777;

pub const fn key_f(n: i32) -> i32 {
    KEY_F0 + n
}

pub fn echo() -> i32 {
    unsafe {
        ioctl(1, ECHO, ptr::null_mut());
    }
    OK
}

pub fn noecho() -> i32 {
    unsafe {
        ioctl(1, NOECHO, ptr::null_mut());
    }
    OK
}

pub fn keypad(_win: *mut Window, _bf: bool) -> i32 {
    ERR
}

pub fn raw() -> i32 {
    unsafe {
        ioctl(1, NOBLOCK, ptr::null_mut());
    }
    OK
}

pub fn noraw() -> i32 {
    unsafe {
        ioctl(1, BLOCK, ptr::null_mut());
    }
    OK
}
