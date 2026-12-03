//! Pure command tokenization, path normalization, number formatting, and passwd matching.

pub const CMD_CAP: usize = 255;

/// Return the `idx`-th whitespace-separated argument in `cmd`.
pub fn get_param(cmd: &[u8], idx: usize) -> Option<&[u8]> {
    cmd.split(|&b| b == b' ').filter(|s| !s.is_empty()).nth(idx)
}

/// Parse an optionally signed ASCII decimal `i32`.
pub fn parse_i32(bytes: &[u8]) -> Option<i32> {
    if bytes.is_empty() {
        return None;
    }
    let (neg, digits) = if let Some(rest) = bytes.strip_prefix(b"-") {
        (true, rest)
    } else {
        (false, bytes)
    };
    if digits.is_empty() {
        return None;
    }
    let mut val = 0i32;
    for &b in digits {
        if !b.is_ascii_digit() {
            return None;
        }
        val = val.wrapping_mul(10).wrapping_add((b - b'0') as i32);
    }
    Some(if neg { val.wrapping_neg() } else { val })
}

/// Parse a non-negative ASCII UID field from `/floppy/passwd`.
pub fn parse_uid(bytes: &[u8]) -> Option<i32> {
    if bytes.is_empty() {
        return None;
    }
    let mut val = 0i32;
    for &b in bytes {
        if !b.is_ascii_digit() {
            return None;
        }
        val = val.wrapping_mul(10).wrapping_add((b - b'0') as i32);
    }
    Some(val)
}

/// Resolve a relative or absolute `param` path against `cur_dir` into NUL-terminated `out`.
pub fn join_path(cur_dir: &[u8], param: &[u8], out: &mut [u8; 255]) -> usize {
    let mut pos = 0usize;
    if param.starts_with(b"/") {
        let len = param.len().min(254);
        out[..len].copy_from_slice(&param[..len]);
        out[len] = 0;
        return len;
    }
    let dlen = cur_dir.len().min(254);
    out[..dlen].copy_from_slice(&cur_dir[..dlen]);
    pos += dlen;
    if pos == 0 || out[pos - 1] != b'/' {
        if pos < 254 {
            out[pos] = b'/';
            pos += 1;
        }
    }
    let plen = param.len().min(254 - pos);
    out[pos..pos + plen].copy_from_slice(&param[..plen]);
    pos += plen;
    out[pos] = 0;
    pos
}

/// Format an unsigned 32-bit integer into decimal ASCII inside `out`, returning the byte length.
pub fn format_u32(mut v: u32, out: &mut [u8; 24]) -> usize {
    if v == 0 {
        out[0] = b'0';
        return 1;
    }
    let mut tmp = [0u8; 24];
    let mut i = 0usize;
    while v > 0 {
        tmp[i] = b'0' + (v % 10) as u8;
        v /= 10;
        i += 1;
    }
    for j in 0..i {
        out[j] = tmp[i - 1 - j];
    }
    i
}

/// Collapse runs of spaces and strip leading/trailing spaces into NUL-terminated `out`.
pub fn trim_cmd(src: &[u8], out: &mut [u8; CMD_CAP]) -> usize {
    let mut pt = 0usize;
    let mut need_space = false;
    for &b in src {
        if b == 0 {
            break;
        }
        if b == b' ' {
            if pt > 0 {
                need_space = true;
            }
        } else {
            if need_space && pt < CMD_CAP - 1 {
                out[pt] = b' ';
                pt += 1;
                need_space = false;
            }
            if pt < CMD_CAP - 1 {
                out[pt] = b;
                pt += 1;
            }
        }
    }
    out[pt] = 0;
    pt
}

/// Compute the shortened directory length when executing `cd ..`.
pub fn cd_parent_len(cur_dir: &[u8], cur_len: usize) -> usize {
    let mut n = cur_len.min(cur_dir.len());
    if n <= 1 {
        return n;
    }
    loop {
        n -= 1;
        if cur_dir[n] == b'/' || n == 0 {
            break;
        }
    }
    if n == 0 {
        1
    } else {
        n
    }
}

/// Look up `(want_user, want_hash)` in `user:hash:uid` lines from `/floppy/passwd`.
pub fn match_passwd_entry(passwd_data: &[u8], want_user: &[u8], want_hash: &[u8]) -> Option<i32> {
    for line in passwd_data.split(|&b| b == b'\n') {
        let line = line.strip_suffix(b"\r").unwrap_or(line);
        if line.is_empty() {
            continue;
        }
        let mut parts = line.splitn(3, |&b| b == b':');
        let (Some(u), Some(h), Some(uid_bytes)) = (parts.next(), parts.next(), parts.next()) else {
            continue;
        };
        if u == want_user && h == want_hash {
            if let Some(uid) = parse_uid(uid_bytes) {
                return Some(uid);
            }
        }
    }
    None
}
