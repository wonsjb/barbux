use core::ffi::c_int;

#[unsafe(no_mangle)]
pub extern "C" fn iswordseparator(c: c_int) -> c_int {
    (isspace(c) != 0
        || c == b',' as c_int
        || c == b';' as c_int
        || c == b'|' as c_int
        || c == b'&' as c_int) as c_int
}

#[unsafe(no_mangle)]
pub extern "C" fn isblank(c: c_int) -> c_int {
    (c == b' ' as c_int || c == b'\t' as c_int) as c_int
}

#[unsafe(no_mangle)]
pub extern "C" fn isspace(c: c_int) -> c_int {
    (isblank(c) != 0 || c == b'\n' as c_int || c == b'\r' as c_int) as c_int
}

#[unsafe(no_mangle)]
pub extern "C" fn ispunct(c: c_int) -> c_int {
    (isalnum(c) == 0 && isprint(c) != 0) as c_int
}

#[unsafe(no_mangle)]
pub extern "C" fn isprint(c: c_int) -> c_int {
    (c >= b' ' as c_int && c <= b'~' as c_int) as c_int
}

#[unsafe(no_mangle)]
pub extern "C" fn islower(c: c_int) -> c_int {
    (c >= b'a' as c_int && c <= b'z' as c_int) as c_int
}

#[unsafe(no_mangle)]
pub extern "C" fn isupper(c: c_int) -> c_int {
    (c >= b'A' as c_int && c <= b'Z' as c_int) as c_int
}

#[unsafe(no_mangle)]
pub extern "C" fn isxdigit(c: c_int) -> c_int {
    (isdigit(c) != 0
        || (c >= b'a' as c_int && c <= b'f' as c_int)
        || (c >= b'A' as c_int && c <= b'F' as c_int)) as c_int
}

#[unsafe(no_mangle)]
pub extern "C" fn isalpha(c: c_int) -> c_int {
    ((c >= b'a' as c_int && c <= b'z' as c_int) || (c >= b'A' as c_int && c <= b'Z' as c_int))
        as c_int
}

#[unsafe(no_mangle)]
pub extern "C" fn isdigit(c: c_int) -> c_int {
    (c >= b'0' as c_int && c <= b'9' as c_int) as c_int
}

#[unsafe(no_mangle)]
pub extern "C" fn isalnum(c: c_int) -> c_int {
    (isalpha(c) != 0 || isdigit(c) != 0) as c_int
}

#[unsafe(no_mangle)]
pub extern "C" fn isgraph(c: c_int) -> c_int {
    (c >= b'!' as c_int && c <= b'~' as c_int && c != b' ' as c_int) as c_int
}

#[unsafe(no_mangle)]
pub extern "C" fn isascii(c: c_int) -> c_int {
    (c < 128) as c_int
}

#[unsafe(no_mangle)]
pub extern "C" fn iscntrl(c: c_int) -> c_int {
    (c < 32) as c_int
}

#[unsafe(no_mangle)]
pub extern "C" fn tolower(c: c_int) -> c_int {
    if c >= b'A' as c_int && c <= b'Z' as c_int {
        c - (b'A' as c_int) + (b'a' as c_int)
    } else {
        c
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn toupper(c: c_int) -> c_int {
    if c >= b'a' as c_int && c <= b'z' as c_int {
        c - (b'a' as c_int) + (b'A' as c_int)
    } else {
        c
    }
}
