//! Pure keymap line parser for Linux/Barbux `latin1.*` files.

/// Map a symbolic keyname token (e.g. `Return`, `eacute`, `bracketleft`) to its Latin-1 byte.
pub fn name_to_byte(tok: &[u8]) -> Option<u8> {
    let val = match tok {
        b"Escape" | b"dead_" | b"Control" | b"twosuperior" | b"Shift" | b"Alt"
        | b"Caps_Lock" => 0,
        b"Tab" => b'\t',
        b"Return" => b'\n',
        b"Delete" => 127,
        b"space" => b' ',
        b"ampersand" => b'&',
        b"eacute" => 0xe9,
        b"quotedbl" => b'"',
        b"apostrophe" => b'\'',
        b"parenleft" => b'(',
        b"minus" => b'-',
        b"egrave" => 0xe8,
        b"underscore" => b'_',
        b"ccedilla" => 0xe7,
        b"agrave" => 0xe0,
        b"parenright" => b')',
        b"equal" => b'=',
        b"dollar" => b'$',
        b"ugrave" => 0xf9,
        b"asterisk" => b'*',
        b"comma" => b',',
        b"semicolon" => b';',
        b"colon" => b':',
        b"exclam" => b'!',
        b"less" => b'<',
        b"one" => b'1',
        b"two" => b'2',
        b"three" => b'3',
        b"four" => b'4',
        b"five" => b'5',
        b"six" => b'6',
        b"seven" => b'7',
        b"eight" => b'8',
        b"nine" => b'9',
        b"zero" => b'0',
        b"degree" => 0xb0,
        b"plus" => b'+',
        b"sterling" => 0xa3,
        b"percent" => b'%',
        b"mu" => 0xb5,
        b"question" => b'?',
        b"period" => b'.',
        b"slash" => b'/',
        b"section" => 0xa7,
        b"greater" => b'>',
        b"numbersign" => b'#',
        b"braceleft" => b'{',
        b"bracketleft" => b'[',
        b"bar" => b'|',
        b"backslash" => b'\\',
        b"at" => b'@',
        b"bracketright" => b']',
        b"braceright" => b'}',
        b"currency" => 0xa4,
        _ => return None,
    };
    Some(val)
}

/// Apply one key token (single printable byte or named key symbol) to `dst`.
pub fn map_token(tok: &[u8], dst: &mut u8) {
    if tok.len() == 1 {
        *dst = tok[0];
    } else if tok.len() > 1 {
        if let Some(b) = name_to_byte(tok) {
            *dst = b;
        }
    }
}

/// Parse one line from a keymap file, updating `min`, `maj`, `altg`.
/// Returns `false` when `EOF` is reached, `true` to keep scanning.
pub fn parse_line(
    line: &[u8],
    min: &mut [u8; 128],
    maj: &mut [u8; 128],
    altg: &mut [u8; 128],
) -> bool {
    let line = line.strip_suffix(b"\r").unwrap_or(line);
    if line.starts_with(b"EOF") {
        return false;
    }
    let mut parts = line
        .split(|&b| b == b' ' || b == b'\t')
        .filter(|s| !s.is_empty());
    let Some(kw) = parts.next() else {
        return true;
    };
    if kw != b"keycode" {
        return true;
    }
    let Some(code_tok) = parts.next() else {
        return true;
    };
    let mut kc: usize = 0;
    for &b in code_tok {
        if b.is_ascii_digit() {
            kc = kc * 10 + (b - b'0') as usize;
        }
    }
    if kc >= 128 {
        return true;
    }
    if parts.next() != Some(b"=") {
        if let Some(tok) = code_tok.split(|&b| b == b'=').nth(1) {
            if !tok.is_empty() {
                map_token(tok, &mut min[kc]);
            }
        }
    } else if let Some(mn) = parts.next() {
        map_token(mn, &mut min[kc]);
    }
    if let Some(mj) = parts.next() {
        map_token(mj, &mut maj[kc]);
    }
    if let Some(ag) = parts.next() {
        map_token(ag, &mut altg[kc]);
    }
    true
}

/// Streaming line accumulator for parsing chunked keymap files without allocation.
pub struct KeymapScanner {
    line: [u8; 128],
    idx: usize,
}

impl KeymapScanner {
    pub const fn new() -> Self {
        Self {
            line: [0u8; 128],
            idx: 0,
        }
    }

    /// Feed a byte chunk; returns `false` if an `EOF` line stopped scanning early.
    pub fn feed(
        &mut self,
        bytes: &[u8],
        min: &mut [u8; 128],
        maj: &mut [u8; 128],
        altg: &mut [u8; 128],
    ) -> bool {
        for &ch in bytes {
            if ch == b'\n' {
                let cont = parse_line(&self.line[..self.idx], min, maj, altg);
                self.idx = 0;
                if !cont {
                    return false;
                }
            } else if self.idx < self.line.len() {
                self.line[self.idx] = ch;
                self.idx += 1;
            }
        }
        true
    }

    /// Flush any final line without a trailing newline at end-of-stream.
    pub fn finish(&mut self, min: &mut [u8; 128], maj: &mut [u8; 128], altg: &mut [u8; 128]) {
        if self.idx > 0 {
            let _ = parse_line(&self.line[..self.idx], min, maj, altg);
            self.idx = 0;
        }
    }
}
