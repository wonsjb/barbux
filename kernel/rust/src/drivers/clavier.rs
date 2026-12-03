use core::ffi::{c_char, c_int, c_uint, c_void};

use crate::arch::x86_32::inb;
use crate::arch::x86_32::interrupt::register_irq;
use crate::drivers::console::{
    get_current_console, printk, putchar_clavier, set_current_console, set_pending,
};
use crate::drivers::pic::pic_ack_interrupt;
use crate::ffi::{Process, TrapFrame};
use crate::klib::mem::memcpy;

#[unsafe(no_mangle)]
pub static mut __debug: c_int = 0;

static mut CTRL: c_int = 0;
static mut ALT: c_int = 0;
static mut SHIFT: c_int = 0;

static mut MIN: [u8; 128] = [
    0, 0xb2, b'&', 0xe9, b'"', b'\'', b'(', b'-', 0xe8, b'_',
    0xe7, 0xe0, b')', b'=', 127, 0, b'a', b'z', b'e', b'r',
    b't', b'y', b'u', b'i', b'o', b'p', b'^', b'$', b'\n', 0,
    b'q', b's', b'd', b'f', b'g', b'h', b'j', b'k', b'l', b'm',
    0xf9, b'*', 0, b'<', b'w', b'x', b'c', b'v', b'b', b'n',
    b',', b';', b':', b'!', 0, 0, 0, b' ', 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    b'-', b'7', b'8', b'9', b'+', b'4', b'5', b'6', 0, b'1',
    b'2', b'3', b'0', b'.', 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
];

static mut MAJ: [u8; 128] = [
    0, 0, b'~', b'1', b'2', b'3', b'4', b'5', b'6', b'7',
    b'8', b'9', b'0', 0xb0, b'+', 0, b'A', b'Z', b'E', b'R',
    b'T', b'Y', b'U', b'I', b'O', b'P', 0, 0xa3, b'\n', 0,
    b'Q', b'S', b'D', b'F', b'G', b'H', b'J', b'K', b'L', b'M',
    b'%', 0xb5, 0, b'>', b'W', b'X', b'C', b'V', b'B', b'N',
    b'?', b'.', b'/', 0xa7, 0, 0, 0, b' ', 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
];

static mut ALTG: [u8; 128] = [0; 128];

#[unsafe(no_mangle)]
pub unsafe extern "C" fn init_clavier() {
    unsafe {
        __debug = 0;
        register_irq(1, Some(do_clavier));
        CTRL = 0;
        ALT = 0;
        SHIFT = 0;
        printk(c"Clavier initialise\n".as_ptr());
    }
}

unsafe fn scan_to_ascii(a: u8) -> i8 {
    let make = ((a & 0x80) >> 7) != 1;
    let ua = (a & 0x7f) as usize;
    unsafe {
        if SHIFT == 0 && CTRL == 0 && ALT == 0 && make {
            return MIN[ua] as i8;
        }
        if SHIFT != 0 && CTRL == 0 && ALT == 0 && make {
            return MAJ[ua] as i8;
        }
        if SHIFT == 0 && CTRL == 0 && ALT != 0 && make {
            return ALTG[ua] as i8;
        }
    }
    -1
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn special(a: c_char) -> c_int {
    let raw = a as u8;
    let make = (((raw & 0x80) >> 7) != 1) as c_int;
    let ua = raw & 0x7f;

    unsafe {
        if (59..=68).contains(&ua) {
            if make == 0 {
                return 1;
            }
            set_current_console((ua as c_int) - 59);
            return 1;
        }

        if make != 0 && CTRL != 0 && ALT != 0 && MIN[ua as usize] == b'0' {
            __debug = 0;
        }
        if make != 0 && CTRL != 0 && ALT != 0 && MIN[ua as usize] == b'1' {
            __debug = 1;
        }

        match ua {
            29 => CTRL = make,
            42 => {
                if SHIFT == 0 {
                    SHIFT = make;
                } else {
                    SHIFT = 0;
                }
            }
            56 => ALT = make,
            _ => return 0,
        }
    }
    1
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn wait_for_clavier(ask: *mut Process) {
    unsafe {
        set_pending((*ask).console, ask);
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn do_clavier(interrupt: c_uint, _tf: *mut TrapFrame) {
    unsafe {
        let i = get_current_console();
        let a = inb(0x60);
        if special(a as c_char) == 0 {
            let ascii = scan_to_ascii(a);
            if ascii != -1 {
                putchar_clavier(ascii as c_char, i);
            }
        }
        pic_ack_interrupt(interrupt);
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn load_keymap(
    _min: *mut c_char,
    _maj: *mut c_char,
    _altg: *mut c_char,
) -> c_int {
    unsafe {
        memcpy((&raw mut MIN) as *mut c_void, _min as *const c_void, 128);
        memcpy((&raw mut MAJ) as *mut c_void, _maj as *const c_void, 128);
        memcpy((&raw mut ALTG) as *mut c_void, _altg as *const c_void, 128);
    }
    0
}
