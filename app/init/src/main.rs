#![no_std]
#![no_main]

use core::ffi::c_char;
use core::ptr;

use barbux_libb::console::console_create;
use barbux_libb::file::{close, mount, open, read, O_RDONLY};
use barbux_libb::net::add_ip;
use barbux_libb::println;
use barbux_libb::process::exec;

barbux_libb::entry!(main);

struct Parser<'a> {
    src: &'a [u8],
    pos: usize,
}

#[derive(Copy, Clone, PartialEq, Eq)]
enum Tok<'a> {
    Punct(u8),
    Word(&'a [u8]),
    Eof,
}

impl<'a> Parser<'a> {
    fn new(src: &'a [u8]) -> Self {
        Self { src, pos: 0 }
    }

    fn skip_ws_and_comments(&mut self) {
        while self.pos < self.src.len() {
            let b = self.src[self.pos];
            if b == b'#' {
                while self.pos < self.src.len() && self.src[self.pos] != b'\n' {
                    self.pos += 1;
                }
            } else if b == b' ' || b == b'\t' || b == b'\r' || b == b'\n' {
                self.pos += 1;
            } else {
                break;
            }
        }
    }

    fn next(&mut self) -> Tok<'a> {
        self.skip_ws_and_comments();
        if self.pos >= self.src.len() {
            return Tok::Eof;
        }
        let b = self.src[self.pos];
        if matches!(b, b'.' | b'{' | b'}' | b';' | b'=') {
            self.pos += 1;
            return Tok::Punct(b);
        }
        let start = self.pos;
        while self.pos < self.src.len() {
            let c = self.src[self.pos];
            if matches!(c, b' ' | b'\t' | b'\r' | b'\n' | b'#' | b'.' | b'{' | b'}' | b';' | b'=')
            {
                break;
            }
            self.pos += 1;
        }
        Tok::Word(&self.src[start..self.pos])
    }

    fn peek(&mut self) -> Tok<'a> {
        let saved = self.pos;
        let t = self.next();
        self.pos = saved;
        t
    }

    fn expect_punct(&mut self, ch: u8) -> bool {
        matches!(self.next(), Tok::Punct(b) if b == ch)
    }

    fn expect_word(&mut self) -> Option<&'a [u8]> {
        match self.next() {
            Tok::Word(w) => Some(w),
            _ => None,
        }
    }
}

fn parse_u32(bytes: &[u8]) -> Option<u32> {
    if bytes.is_empty() {
        return None;
    }
    let mut val: u32 = 0;
    for &b in bytes {
        if !b.is_ascii_digit() {
            return None;
        }
        val = val.wrapping_mul(10).wrapping_add((b - b'0') as u32);
    }
    Some(val)
}

fn copy_cstr<const N: usize>(dst: &mut [u8; N], src: &[u8]) -> *const c_char {
    let len = src.len().min(N - 1);
    dst[..len].copy_from_slice(&src[..len]);
    dst[len] = 0;
    dst.as_ptr() as *const c_char
}

#[derive(Copy, Clone)]
enum Section {
    Network,
    Console,
    Exec,
    Mount,
}

fn handle_network_sub(p: &mut Parser<'_>, sub: &[u8]) {
    let mut dev_buf = [0u8; 64];
    let mut sub_buf = [0u8; 64];
    let mut dev_set = false;
    let mut id: i32 = 0;
    let mut octets: [u8; 4] = [0; 4];

    loop {
        match p.peek() {
            Tok::Punct(b'}') | Tok::Eof => {
                let _ = p.next();
                break;
            }
            Tok::Word(key) => {
                let _ = p.next();
                if !p.expect_punct(b'=') {
                    break;
                }
                let Some(val1) = p.expect_word() else {
                    break;
                };
                if matches!(p.peek(), Tok::Punct(b'.')) {
                    let _ = p.next();
                    let a = parse_u32(val1).unwrap_or(0) as u8;
                    let b = parse_u32(p.expect_word().unwrap_or(b"0")).unwrap_or(0) as u8;
                    let _ = p.expect_punct(b'.');
                    let c = parse_u32(p.expect_word().unwrap_or(b"0")).unwrap_or(0) as u8;
                    let _ = p.expect_punct(b'.');
                    let d = parse_u32(p.expect_word().unwrap_or(b"0")).unwrap_or(0) as u8;
                    let _ = p.expect_punct(b';');
                    if key == b"ip" {
                        octets = [a, b, c, d];
                    }
                } else {
                    let _ = p.expect_punct(b';');
                    if key == b"module" {
                        copy_cstr(&mut dev_buf, val1);
                        dev_set = true;
                    } else if key == b"id" {
                        id = parse_u32(val1).unwrap_or(0) as i32;
                    }
                }
            }
            _ => {
                let _ = p.next();
            }
        }
    }

    let ip: u32 = (octets[0] as u32)
        | ((octets[1] as u32) << 8)
        | ((octets[2] as u32) << 16)
        | ((octets[3] as u32) << 24);
    let dev_ptr = if dev_set {
        dev_buf.as_ptr() as *const c_char
    } else {
        ptr::null()
    };
    let sub_ptr = copy_cstr(&mut sub_buf, sub);
    unsafe {
        add_ip(dev_ptr, sub_ptr, id, ip);
    }
    let sub_str = core::str::from_utf8(sub).unwrap_or("net");
    println!(
        "Ip added : {} => {}.{}.{}.{}",
        sub_str, octets[0], octets[1], octets[2], octets[3]
    );
}

fn handle_mount_sub(p: &mut Parser<'_>, sub: &[u8]) {
    let mut sub_buf = [0u8; 255];
    let mut path_buf = [0u8; 255];
    let mut mod_buf = [0u8; 255];
    let mut opt_buf = [0u8; 255];
    let mut has_path = false;
    let mut has_mod = false;
    let mut has_opt = false;

    loop {
        match p.peek() {
            Tok::Punct(b'}') | Tok::Eof => {
                let _ = p.next();
                break;
            }
            Tok::Word(key) => {
                let _ = p.next();
                if !p.expect_punct(b'=') {
                    break;
                }
                if let Some(val) = p.expect_word() {
                    if key == b"path" {
                        copy_cstr(&mut path_buf, val);
                        has_path = true;
                    } else if key == b"module" {
                        copy_cstr(&mut mod_buf, val);
                        has_mod = true;
                    } else if key == b"option" {
                        copy_cstr(&mut opt_buf, val);
                        has_opt = true;
                    }
                }
                while !matches!(p.peek(), Tok::Punct(b';') | Tok::Punct(b'}') | Tok::Eof) {
                    let _ = p.next();
                }
                if matches!(p.peek(), Tok::Punct(b';')) {
                    let _ = p.next();
                }
            }
            _ => {
                let _ = p.next();
            }
        }
    }

    let fs_ptr = copy_cstr(&mut sub_buf, sub);
    let mod_ptr = if has_mod {
        mod_buf.as_ptr() as *const c_char
    } else {
        ptr::null()
    };
    let path_ptr = if has_path {
        path_buf.as_ptr() as *const c_char
    } else {
        ptr::null()
    };
    let opt_ptr = if has_opt {
        opt_buf.as_ptr() as *const c_char
    } else {
        ptr::null()
    };
    unsafe {
        mount(fs_ptr, mod_ptr, path_ptr, opt_ptr);
    }
}

fn handle_exec_sub(
    p: &mut Parser<'_>,
    saved_path: &mut [u8; 255],
    saved_len: &mut usize,
    saved_console: &mut i32,
    has_saved: &mut bool,
) {
    let mut path_buf = [0u8; 255];
    let mut path_len = 0usize;
    let mut console: i32 = 0;

    loop {
        match p.peek() {
            Tok::Punct(b'}') | Tok::Eof => {
                let _ = p.next();
                break;
            }
            Tok::Word(key) => {
                let _ = p.next();
                if !p.expect_punct(b'=') {
                    break;
                }
                if let Some(val) = p.expect_word() {
                    if key == b"path" {
                        let len = val.len().min(254);
                        path_buf[..len].copy_from_slice(&val[..len]);
                        path_buf[len] = 0;
                        path_len = len;
                    } else if key == b"console" {
                        console = parse_u32(val).unwrap_or(0) as i32;
                    }
                }
                let _ = p.expect_punct(b';');
            }
            _ => {
                let _ = p.next();
            }
        }
    }

    if path_len == 0 {
        return;
    }

    if console != 0 {
        let ret = unsafe { exec(path_buf.as_ptr() as *const c_char, console, 0) };
        if ret < 0 {
            let pstr = core::str::from_utf8(&path_buf[..path_len]).unwrap_or("?");
            println!("init: execution of {} failed: {}", pstr, ret);
        }
    } else {
        *saved_path = path_buf;
        *saved_len = path_len;
        *saved_console = console;
        *has_saved = true;
    }
}

fn parse_section(p: &mut Parser<'_>, sec_name: &[u8]) {
    let sec = match sec_name {
        b"network" => Section::Network,
        b"console" => Section::Console,
        b"exec" => Section::Exec,
        b"mount" => Section::Mount,
        _ => {
            let s = core::str::from_utf8(sec_name).unwrap_or("?");
            println!("Error : {} section unknown. Can't continue.", s);
            return;
        }
    };

    let mut saved_path = [0u8; 255];
    let mut saved_len = 0usize;
    let mut saved_console = 0i32;
    let mut has_saved = false;

    if !p.expect_punct(b'{') {
        return;
    }

    loop {
        match p.peek() {
            Tok::Punct(b'}') | Tok::Eof => {
                let _ = p.next();
                break;
            }
            Tok::Word(b"subsection") => {
                let _ = p.next();
                let Some(sub_name) = p.expect_word() else {
                    break;
                };
                if !p.expect_punct(b'{') {
                    break;
                }
                match sec {
                    Section::Network => handle_network_sub(p, sub_name),
                    Section::Mount => handle_mount_sub(p, sub_name),
                    Section::Exec => handle_exec_sub(
                        p,
                        &mut saved_path,
                        &mut saved_len,
                        &mut saved_console,
                        &mut has_saved,
                    ),
                    Section::Console => loop {
                        match p.next() {
                            Tok::Punct(b'}') | Tok::Eof => break,
                            _ => {}
                        }
                    },
                }
            }
            Tok::Word(key) => {
                let _ = p.next();
                if p.expect_punct(b'=') {
                    let val = p.expect_word();
                    while !matches!(p.peek(), Tok::Punct(b';') | Tok::Punct(b'}') | Tok::Eof) {
                        let _ = p.next();
                    }
                    if matches!(p.peek(), Tok::Punct(b';')) {
                        let _ = p.next();
                    }
                    if matches!(sec, Section::Console) && key == b"nb" {
                        if let Some(v) = val.and_then(parse_u32) {
                            for _ in 1..v {
                                unsafe {
                                    console_create();
                                }
                            }
                        }
                    }
                }
            }
            _ => {
                let _ = p.next();
            }
        }
    }

    if matches!(sec, Section::Exec) && has_saved {
        let ret = unsafe { exec(saved_path.as_ptr() as *const c_char, saved_console, 0) };
        if ret < 0 {
            let pstr = core::str::from_utf8(&saved_path[..saved_len]).unwrap_or("?");
            println!("init: execution of {} failed: {}", pstr, ret);
        }
    }
}

fn main() -> i32 {
    println!("Barbux Init program");

    let fd = unsafe { open(c"/floppy/etc/init.bs".as_ptr(), O_RDONLY) };
    if fd < 0 {
        println!("init: unable to open /floppy/etc/init.bs ({})", fd);
        return -1;
    }

    let mut buf = [0u8; 4096];
    let mut total = 0usize;
    while total < buf.len() {
        let n = unsafe {
            read(
                fd,
                buf.as_mut_ptr().add(total) as *mut c_char,
                (buf.len() - total) as i32,
            )
        };
        if n <= 0 {
            break;
        }
        total += n as usize;
    }
    unsafe {
        close(fd);
    }

    let mut parser = Parser::new(&buf[..total]);
    loop {
        match parser.next() {
            Tok::Word(b"begin") => {}
            Tok::Word(b"section") => {
                if let Some(sec_name) = parser.expect_word() {
                    parse_section(&mut parser, sec_name);
                }
            }
            Tok::Word(b"end") | Tok::Eof => break,
            _ => {}
        }
    }

    0
}
