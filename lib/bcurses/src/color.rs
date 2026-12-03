use crate::{ERR, OK};

pub const COLOR_BLACK: i16 = 0;
pub const COLOR_BLUE: i16 = 1;
pub const COLOR_GREEN: i16 = 2;
pub const COLOR_CYAN: i16 = 3;
pub const COLOR_RED: i16 = 4;
pub const COLOR_MAGENTA: i16 = 5;
pub const COLOR_YELLOW: i16 = 6;
pub const COLOR_WHITE: i16 = 7;

#[derive(Copy, Clone)]
struct ColorPair {
    fg: u8,
    bg: u8,
    code: u8,
}

static mut COLOR_PAIRS: [ColorPair; 256] = [ColorPair {
    fg: 0,
    bg: 0,
    code: 0,
}; 256];

static mut COLOR_STARTED: bool = false;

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
        for slot in &mut *(&raw mut COLOR_PAIRS) {
            *slot = ColorPair {
                fg: 0,
                bg: 0,
                code: 0x07,
            };
        }
        COLOR_PAIRS[0] = ColorPair {
            fg: COLOR_WHITE as u8,
            bg: COLOR_BLACK as u8,
            code: 0x07,
        };
        COLOR_STARTED = true;
    }
    OK
}

pub fn init_pair(pair: i16, fg: i16, bg: i16) -> i32 {
    if has_colors() && pair > 0 && pair < 256 {
        let f = (fg as u8) & 0x0f;
        let b = (bg as u8) & 0x0f;
        unsafe {
            COLOR_PAIRS[pair as usize] = ColorPair {
                fg: f,
                bg: b,
                code: f | (b << 4),
            };
        }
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
    if has_colors() && (0..256).contains(&pair) {
        unsafe {
            let entry = COLOR_PAIRS[pair as usize];
            if let Some(f) = fg {
                *f = entry.fg as i16;
            }
            if let Some(b) = bg {
                *b = entry.bg as i16;
            }
        }
        OK
    } else {
        ERR
    }
}

pub fn color_pair(pair: i32) -> u8 {
    if has_colors() && pair > 0 && pair < 256 {
        unsafe { COLOR_PAIRS[pair as usize].code }
    } else {
        0x07
    }
}
