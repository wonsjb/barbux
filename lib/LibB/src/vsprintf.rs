use core::ffi::{c_char, c_int, c_uint, c_void, VaList};

use crate::console::writestring;
use crate::fichier::{fwrite, File};
use crate::string::{stringnlen, strlen};

const ZEROPAD: i32 = 1;
const SIGN: i32 = 2;
const PLUS: i32 = 4;
const SPACE: i32 = 8;
const LEFT: i32 = 16;
const SPECIAL: i32 = 32;
const SMALL: i32 = 64;

#[inline]
fn is_digit(c: u8) -> bool {
    c.is_ascii_digit()
}

struct StrSink {
    cur: *mut u8,
    end: *mut u8,
}

impl StrSink {
    fn new(buf: *mut c_char, limit: Option<usize>) -> Self {
        let start = buf as *mut u8;
        let end = match limit {
            Some(lim) if lim > 0 => start.wrapping_add(lim - 1),
            Some(_) => start,
            None => core::ptr::null_mut(),
        };
        Self { cur: start, end }
    }

    #[inline]
    unsafe fn push(&mut self, byte: u8) {
        unsafe {
            if self.end.is_null() || self.cur < self.end {
                *self.cur = byte;
                self.cur = self.cur.add(1);
            }
        }
    }

    #[inline]
    unsafe fn finish(self, base: *mut c_char) -> c_int {
        unsafe {
            *self.cur = 0;
            (self.cur as usize - base as usize) as c_int
        }
    }
}

unsafe fn skip_atoi(s: &mut *const u8) -> c_int {
    let mut val: c_int = 0;
    unsafe {
        while is_digit(**s) {
            val = val.wrapping_mul(10).wrapping_add((**s - b'0') as c_int);
            *s = (*s).add(1);
        }
    }
    val
}

unsafe fn number(
    sink: &mut StrSink,
    num: c_int,
    base: i32,
    mut size: i32,
    mut precision: i32,
    mut flags: i32,
) {
    const UPPER_DIGITS: &[u8; 36] = b"0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    const LOWER_DIGITS: &[u8; 36] = b"0123456789abcdefghijklmnopqrstuvwxyz";

    if !(2..=36).contains(&base) {
        return;
    }

    let digits = if (flags & SMALL) != 0 {
        LOWER_DIGITS
    } else {
        UPPER_DIGITS
    };

    if (flags & LEFT) != 0 {
        flags &= !ZEROPAD;
    }

    let pad_char = if (flags & ZEROPAD) != 0 { b'0' } else { b' ' };
    let sign: u8;
    let mut un: u32;

    if (flags & SIGN) != 0 && num < 0 {
        sign = b'-';
        un = (num as u32).wrapping_neg();
    } else {
        sign = if (flags & PLUS) != 0 {
            b'+'
        } else if (flags & SPACE) != 0 {
            b' '
        } else {
            0
        };
        un = num as u32;
    }

    if sign != 0 {
        size -= 1;
    }
    if (flags & SPECIAL) != 0 {
        if base == 16 {
            size -= 2;
        } else if base == 8 {
            size -= 1;
        }
    }

    let mut tmp = [0u8; 36];
    let mut i: i32 = 0;
    let base_u = base as u32;
    if un == 0 {
        tmp[0] = b'0';
        i = 1;
    } else {
        while un != 0 {
            tmp[i as usize] = digits[(un % base_u) as usize];
            un /= base_u;
            i += 1;
        }
    }

    if i > precision {
        precision = i;
    }
    size -= precision;

    unsafe {
        if (flags & (ZEROPAD | LEFT)) == 0 {
            while size > 0 {
                sink.push(b' ');
                size -= 1;
            }
        }
        if sign != 0 {
            sink.push(sign);
        }
        if (flags & SPECIAL) != 0 {
            if base == 8 {
                sink.push(b'0');
            } else if base == 16 {
                sink.push(b'0');
                sink.push(digits[33]);
            }
        }
        if (flags & LEFT) == 0 {
            while size > 0 {
                sink.push(pad_char);
                size -= 1;
            }
        }
        while i < precision {
            precision -= 1;
            sink.push(b'0');
        }
        while i > 0 {
            i -= 1;
            sink.push(tmp[i as usize]);
        }
        while size > 0 {
            sink.push(b' ');
            size -= 1;
        }
    }
}

unsafe fn vsnprintf_inner(
    buf: *mut c_char,
    limit: Option<usize>,
    fmt: *const c_char,
    mut args: VaList<'_>,
) -> c_int {
    if buf.is_null() || fmt.is_null() || matches!(limit, Some(0)) {
        return 0;
    }

    let mut sink = StrSink::new(buf, limit);
    let mut p = fmt as *const u8;

    unsafe {
        while *p != 0 {
            if *p != b'%' {
                sink.push(*p);
                p = p.add(1);
                continue;
            }

            let mut flags: i32 = 0;
            loop {
                p = p.add(1);
                match *p {
                    b'-' => flags |= LEFT,
                    b'+' => flags |= PLUS,
                    b' ' => flags |= SPACE,
                    b'#' => flags |= SPECIAL,
                    b'0' => flags |= ZEROPAD,
                    _ => break,
                }
            }

            let mut field_width: i32 = -1;
            if is_digit(*p) {
                field_width = skip_atoi(&mut p);
            } else if *p == b'*' {
                p = p.add(1);
                field_width = args.next_arg::<c_int>();
                if field_width < 0 {
                    field_width = -field_width;
                    flags |= LEFT;
                }
            }

            let mut precision: i32 = -1;
            if *p == b'.' {
                p = p.add(1);
                if is_digit(*p) {
                    precision = skip_atoi(&mut p);
                } else if *p == b'*' {
                    p = p.add(1);
                    precision = args.next_arg::<c_int>();
                }
                if precision < 0 {
                    precision = 0;
                }
            }

            if *p == b'h' || *p == b'l' || *p == b'L' {
                p = p.add(1);
            }

            match *p {
                b'c' => {
                    if (flags & LEFT) == 0 {
                        field_width -= 1;
                        while field_width > 0 {
                            sink.push(b' ');
                            field_width -= 1;
                        }
                    }
                    let ch = args.next_arg::<c_int>() as u8;
                    sink.push(ch);
                    field_width -= 1;
                    while field_width > 0 {
                        sink.push(b' ');
                        field_width -= 1;
                    }
                }
                b's' => {
                    let mut s = args.next_arg::<*const c_char>();
                    if s.is_null() {
                        s = c"<NULL>".as_ptr();
                    }
                    let mut len = strlen(s);
                    if precision >= 0 && len > precision {
                        len = precision;
                    }
                    if (flags & LEFT) == 0 {
                        while len < field_width {
                            field_width -= 1;
                            sink.push(b' ');
                        }
                    }
                    for i in 0..len {
                        sink.push(*s.add(i as usize) as u8);
                    }
                    while len < field_width {
                        field_width -= 1;
                        sink.push(b' ');
                    }
                }
                b'o' => {
                    let v = args.next_arg::<c_uint>() as c_int;
                    number(&mut sink, v, 8, field_width, precision, flags);
                }
                b'p' => {
                    if field_width == -1 {
                        field_width = 8;
                        flags |= ZEROPAD;
                    }
                    let ptr_val = args.next_arg::<*mut c_void>() as usize as c_int;
                    number(&mut sink, ptr_val, 16, field_width, precision, flags);
                }
                b'x' => {
                    flags |= SMALL;
                    let v = args.next_arg::<c_uint>() as c_int;
                    number(&mut sink, v, 16, field_width, precision, flags);
                }
                b'X' => {
                    let v = args.next_arg::<c_uint>() as c_int;
                    number(&mut sink, v, 16, field_width, precision, flags);
                }
                b'd' | b'i' => {
                    flags |= SIGN;
                    let v = args.next_arg::<c_int>();
                    number(&mut sink, v, 10, field_width, precision, flags);
                }
                b'u' => {
                    let v = args.next_arg::<c_uint>() as c_int;
                    number(&mut sink, v, 10, field_width, precision, flags);
                }
                b'n' => {
                    let ip = args.next_arg::<*mut c_int>();
                    *ip = (sink.cur as usize - buf as usize) as c_int;
                }
                other => {
                    if other != b'%' {
                        sink.push(b'%');
                    }
                    if other != 0 {
                        sink.push(other);
                    } else {
                        p = p.sub(1);
                    }
                }
            }

            p = p.add(1);
        }

        sink.finish(buf)
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn vsprintf(buf: *mut c_char, fmt: *const c_char, args: VaList<'_>) -> c_int {
    unsafe { vsnprintf_inner(buf, None, fmt, args) }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn vsnprintf(
    buf: *mut c_char,
    size: usize,
    fmt: *const c_char,
    args: VaList<'_>,
) -> c_int {
    unsafe { vsnprintf_inner(buf, Some(size), fmt, args) }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn sprintf(buffer: *mut c_char, fmt: *const c_char, args: ...) -> c_int {
    unsafe { vsprintf(buffer, fmt, args) }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn printf(fmt: *const c_char, args: ...) -> c_int {
    let mut buffer: [c_char; 512] = [0; 512];
    unsafe {
        let i = vsnprintf_inner(buffer.as_mut_ptr(), Some(buffer.len()), fmt, args);
        writestring(
            buffer.as_ptr(),
            stringnlen(buffer.len() as c_int, buffer.as_ptr()),
        );
        i
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn fprintf(dest: *mut File, fmt: *const c_char, args: ...) -> c_int {
    let mut buffer: [c_char; 512] = [0; 512];
    unsafe {
        let i = vsnprintf_inner(buffer.as_mut_ptr(), Some(buffer.len()), fmt, args);
        fwrite(
            buffer.as_ptr() as *const c_void,
            stringnlen(buffer.len() as c_int, buffer.as_ptr()) as usize,
            1,
            dest,
        );
        i
    }
}
