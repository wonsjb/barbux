//! Pure bcurses color table state, VGA attribute encoding, and byte sanitization.

pub const COLOR_BLACK: i16 = 0;
pub const COLOR_BLUE: i16 = 1;
pub const COLOR_GREEN: i16 = 2;
pub const COLOR_CYAN: i16 = 3;
pub const COLOR_RED: i16 = 4;
pub const COLOR_MAGENTA: i16 = 5;
pub const COLOR_YELLOW: i16 = 6;
pub const COLOR_WHITE: i16 = 7;

pub const ATTR_REVERSE: i16 = 1 << 2;
pub const ATTR_BLINK: i16 = 1 << 3;
pub const ATTR_BOLD: i16 = 1 << 5;
pub const ATTR_INVIS: i16 = 1 << 7;

#[derive(Copy, Clone, Debug, PartialEq, Eq)]
pub struct ColorPair {
    pub fg: u8,
    pub bg: u8,
    pub code: u8,
}

/// Fixed 256-slot CGA/VGA color pair palette table.
pub struct ColorTable {
    pub pairs: [ColorPair; 256],
    pub started: bool,
}

impl ColorTable {
    pub const fn new() -> Self {
        Self {
            pairs: [ColorPair {
                fg: 0,
                bg: 0,
                code: 0,
            }; 256],
            started: false,
        }
    }

    pub fn start(&mut self) {
        for slot in &mut self.pairs {
            *slot = ColorPair {
                fg: 0,
                bg: 0,
                code: 0x07,
            };
        }
        self.pairs[0] = ColorPair {
            fg: COLOR_WHITE as u8,
            bg: COLOR_BLACK as u8,
            code: 0x07,
        };
        self.started = true;
    }

    pub fn init_pair(&mut self, pair: i16, fg: i16, bg: i16) -> bool {
        if pair > 0 && pair < 256 {
            let f = (fg as u8) & 0x0f;
            let b = (bg as u8) & 0x0f;
            self.pairs[pair as usize] = ColorPair {
                fg: f,
                bg: b,
                code: f | (b << 4),
            };
            true
        } else {
            false
        }
    }

    pub fn pair_content(&self, pair: i16) -> Option<(i16, i16)> {
        if (0..256).contains(&pair) {
            let entry = self.pairs[pair as usize];
            Some((entry.fg as i16, entry.bg as i16))
        } else {
            None
        }
    }

    pub fn color_pair(&self, pair: i32) -> u8 {
        if pair > 0 && pair < 256 {
            self.pairs[pair as usize].code
        } else {
            0x07
        }
    }
}

/// Compute a VGA 8-bit attribute byte from base `color` (`fg | (bg << 4)`) and
/// bcurses attribute flags (`ATTR_INVIS`, `ATTR_REVERSE`, `ATTR_BLINK`, `ATTR_BOLD`).
pub fn compute_vga_mode(color: u8, attr: i16) -> u8 {
    if (attr & ATTR_INVIS) != 0 {
        return 0;
    }
    let mut mode = color;
    if (attr & ATTR_REVERSE) != 0 {
        let low = mode & 0x0f;
        let high = (mode >> 4) & 0x0f;
        mode = (low << 4) | high;
    }
    if (attr & ATTR_BLINK) != 0 {
        mode |= 0x80;
    }
    if (attr & ATTR_BOLD) != 0 {
        mode |= 0x08;
    }
    mode
}

/// Sanitize control bytes that would disrupt VGA console emission (`NUL`, `\n`, `ESC`, `DEL`).
pub fn sanitize_console_byte(b: u8) -> u8 {
    match b {
        0 | b'\n' | 27 | 127 => b' ',
        other => other,
    }
}
