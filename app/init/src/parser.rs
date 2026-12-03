//! Pure tokenizer and recursive-descent parser for Barbux `/etc/init.bs` scripts.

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
            if matches!(
                c,
                b' ' | b'\t' | b'\r' | b'\n' | b'#' | b'.' | b'{' | b'}' | b';' | b'='
            ) {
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

/// Parse an unsigned ASCII decimal integer.
pub fn parse_u32(bytes: &[u8]) -> Option<u32> {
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

/// Pack four IPv4 octets into Barbux's little-endian `u32` address representation.
pub fn pack_ipv4(octets: [u8; 4]) -> u32 {
    (octets[0] as u32)
        | ((octets[1] as u32) << 8)
        | ((octets[2] as u32) << 16)
        | ((octets[3] as u32) << 24)
}

#[derive(Copy, Clone)]
enum Section {
    Network,
    Console,
    Exec,
    Mount,
}

/// High-level action decoded from `init.bs`.
#[derive(Debug, Copy, Clone, PartialEq, Eq)]
pub enum InitAction<'a> {
    ConsoleCreate,
    AddIp {
        sub: &'a [u8],
        dev: Option<&'a [u8]>,
        id: i32,
        ip_packed: u32,
        octets: [u8; 4],
    },
    Mount {
        fs: &'a [u8],
        module: Option<&'a [u8]>,
        path: Option<&'a [u8]>,
        option: Option<&'a [u8]>,
    },
    Exec {
        path: &'a [u8],
        console: i32,
    },
    UnknownSection(&'a [u8]),
}

fn handle_network_sub<'a, F: FnMut(InitAction<'a>)>(
    p: &mut Parser<'a>,
    sub: &'a [u8],
    sink: &mut F,
) {
    let mut dev: Option<&'a [u8]> = None;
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
                        dev = Some(val1);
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

    sink(InitAction::AddIp {
        sub,
        dev,
        id,
        ip_packed: pack_ipv4(octets),
        octets,
    });
}

fn handle_mount_sub<'a, F: FnMut(InitAction<'a>)>(
    p: &mut Parser<'a>,
    sub: &'a [u8],
    sink: &mut F,
) {
    let mut path: Option<&'a [u8]> = None;
    let mut module: Option<&'a [u8]> = None;
    let mut option: Option<&'a [u8]> = None;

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
                        path = Some(val);
                    } else if key == b"module" {
                        module = Some(val);
                    } else if key == b"option" {
                        option = Some(val);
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

    sink(InitAction::Mount {
        fs: sub,
        module,
        path,
        option,
    });
}

fn handle_exec_sub<'a, F: FnMut(InitAction<'a>)>(
    p: &mut Parser<'a>,
    saved: &mut Option<(&'a [u8], i32)>,
    sink: &mut F,
) {
    let mut path: Option<&'a [u8]> = None;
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
                    if key == b"path" && !val.is_empty() {
                        path = Some(val);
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

    let Some(path) = path else {
        return;
    };

    if console != 0 {
        sink(InitAction::Exec { path, console });
    } else {
        *saved = Some((path, console));
    }
}

fn parse_section<'a, F: FnMut(InitAction<'a>)>(
    p: &mut Parser<'a>,
    sec_name: &'a [u8],
    sink: &mut F,
) {
    let sec = match sec_name {
        b"network" => Section::Network,
        b"console" => Section::Console,
        b"exec" => Section::Exec,
        b"mount" => Section::Mount,
        _ => {
            sink(InitAction::UnknownSection(sec_name));
            return;
        }
    };

    let mut saved: Option<(&'a [u8], i32)> = None;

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
                    Section::Network => handle_network_sub(p, sub_name, sink),
                    Section::Mount => handle_mount_sub(p, sub_name, sink),
                    Section::Exec => handle_exec_sub(p, &mut saved, sink),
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
                                sink(InitAction::ConsoleCreate);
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

    if matches!(sec, Section::Exec) {
        if let Some((path, console)) = saved {
            sink(InitAction::Exec { path, console });
        }
    }
}

/// Parse an entire `init.bs` buffer and invoke `sink` for each action in execution order
/// (with deferred `console == 0` exec emitted at the close of `section exec`).
pub fn parse_init_script<'a, F: FnMut(InitAction<'a>)>(src: &'a [u8], mut sink: F) {
    let mut parser = Parser::new(src);
    loop {
        match parser.next() {
            Tok::Word(b"begin") => {}
            Tok::Word(b"section") => {
                if let Some(sec_name) = parser.expect_word() {
                    parse_section(&mut parser, sec_name, &mut sink);
                }
            }
            Tok::Word(b"end") | Tok::Eof => break,
            _ => {}
        }
    }
}
