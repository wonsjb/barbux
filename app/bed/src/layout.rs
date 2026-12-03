//! Pure visual column width layout, subslice search, and status-line parser for `bed`.

/// Advance `col` across one byte (`\t` snaps to next 8-column tabstop; others advance by 1).
pub fn advance_vis_col(col: usize, b: u8) -> usize {
    if b == b'\t' {
        col + (8 - (col % 8))
    } else {
        col + 1
    }
}

/// Compute the visual column reached after scanning `byte_idx` bytes from `bytes`,
/// starting at visual column `start_col`.
pub fn visual_col_at(bytes: &[u8], byte_idx: usize, start_col: usize) -> usize {
    let mut col = start_col;
    for &b in bytes.iter().take(byte_idx) {
        col = advance_vis_col(col, b);
    }
    col
}

/// Compute how many leading bytes from `bytes` fit within `max_col` starting at `start_col`.
/// Ensures at least 1 byte is consumed if `bytes` is non-empty.
pub fn fit_byte_end(bytes: &[u8], start_col: usize, max_col: usize) -> usize {
    let mut col = start_col;
    let mut count = 0usize;
    for &b in bytes {
        let next = advance_vis_col(col, b);
        if next > max_col && count > 0 {
            break;
        }
        col = next;
        count += 1;
        if col >= max_col {
            break;
        }
    }
    if count == 0 && !bytes.is_empty() {
        1
    } else {
        count
    }
}

/// Find the starting offset of the first occurrence of non-empty `needle` in `haystack`.
pub fn find_subslice(haystack: &[u8], needle: &[u8]) -> Option<usize> {
    if needle.is_empty() || needle.len() > haystack.len() {
        return None;
    }
    haystack.windows(needle.len()).position(|w| w == needle)
}

/// Parsed command entered at `bed`'s `:` status prompt.
#[derive(Debug, Copy, Clone, PartialEq, Eq)]
pub enum StatusCmd<'a> {
    Open(&'a [u8]),
    OpenCompatError,
    Unknown(u8),
    Flags {
        quit: bool,
        write: bool,
        force: bool,
    },
}

/// Parse a `bed` colon command line (such as `:o path`, `:wq!`, `:q`).
pub fn parse_status_cmd(cmd: &[u8]) -> StatusCmd<'_> {
    let mut quit = false;
    let mut write = false;
    let mut force = false;
    let mut junk: Option<u8> = None;

    let mut i = 0usize;
    while i < cmd.len() {
        match cmd[i] {
            b':' => {}
            b'q' => quit = true,
            b'w' => write = true,
            b'!' => force = true,
            b'o' => {
                if i != 1 {
                    return StatusCmd::OpenCompatError;
                }
                i += 1;
                while i < cmd.len() && cmd[i] == b' ' {
                    i += 1;
                }
                return StatusCmd::Open(&cmd[i..]);
            }
            other => {
                if junk.is_none() {
                    junk = Some(other);
                }
            }
        }
        i += 1;
    }

    if let Some(ch) = junk {
        StatusCmd::Unknown(ch)
    } else {
        StatusCmd::Flags { quit, write, force }
    }
}
