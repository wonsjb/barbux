use crate::color_logic::ColorTable;
pub use crate::color_logic::{
    COLOR_BLACK, COLOR_BLUE, COLOR_CYAN, COLOR_GREEN, COLOR_MAGENTA, COLOR_RED, COLOR_WHITE,
    COLOR_YELLOW,
};
use crate::{ERR, OK};

static mut COLOR_TABLE: ColorTable = ColorTable::new();

pub fn has_colors() -> bool {
    true
}

pub fn can_change_color() -> bool {
    false
}

pub fn start_color() -> i32 {
    if !has_colors() {
        return ERR;
    }
    unsafe {
        (*(&raw mut COLOR_TABLE)).start();
    }
    OK
}

pub fn init_pair(pair: i16, fg: i16, bg: i16) -> i32 {
    if has_colors() && unsafe { (*(&raw mut COLOR_TABLE)).init_pair(pair, fg, bg) } {
        OK
    } else {
        ERR
    }
}

pub fn init_color(_color: i16, _r: i16, _g: i16, _b: i16) -> i32 {
    ERR
}

pub fn color_content(_color: i16, _r: &mut i16, _g: &mut i16, _b: &mut i16) -> i32 {
    ERR
}

pub fn pair_content(pair: i16, fg: Option<&mut i16>, bg: Option<&mut i16>) -> i32 {
    if has_colors() {
        if let Some((f, b)) = unsafe { (*(&raw mut COLOR_TABLE)).pair_content(pair) } {
            if let Some(fg_out) = fg {
                *fg_out = f;
            }
            if let Some(bg_out) = bg {
                *bg_out = b;
            }
            return OK;
        }
    }
    ERR
}

pub fn color_pair(pair: i32) -> u8 {
    if has_colors() {
        unsafe { (*(&raw mut COLOR_TABLE)).color_pair(pair) }
    } else {
        0x07
    }
}
