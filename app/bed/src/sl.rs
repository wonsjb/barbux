use core::fmt::{self, Write};

use barbux_bcurses::{
    cols, lines, mvaddch, mvaddnstr, mvchgat, refresh, A_NORMAL,
};

struct BufWriter<'a> {
    buf: &'a mut [u8],
    pos: usize,
}

impl<'a> BufWriter<'a> {
    fn new(buf: &'a mut [u8]) -> Self {
        Self { buf, pos: 0 }
    }
}

impl Write for BufWriter<'_> {
    fn write_str(&mut self, s: &str) -> fmt::Result {
        for &b in s.as_bytes() {
            if self.pos >= self.buf.len() {
                break;
            }
            self.buf[self.pos] = if (0x20..=0xfe).contains(&b) { b } else { b' ' };
            self.pos += 1;
        }
        Ok(())
    }
}

pub struct StatusLine {
    buf: [u8; 80],
}

impl StatusLine {
    pub const fn new() -> Self {
        Self { buf: [b' '; 80] }
    }

    fn flush_line(&self) {
        let row = lines() - 1;
        mvaddnstr(row, 0, &self.buf, 80);
        refresh();
    }

    pub fn draw(&mut self) {
        let row = lines() - 2;
        let max_cols = cols();
        for x in 0..max_cols {
            mvaddch(row, x, b'_' as i32);
        }
        mvchgat(row, 0, -1, A_NORMAL, 2);
        self.buf.fill(b' ');
        self.flush_line();
    }

    pub fn left_str(&mut self, s: &str) {
        self.buf.fill(b' ');
        let n = s.len().min(80);
        self.buf[..n].copy_from_slice(&s.as_bytes()[..n]);
        self.flush_line();
    }

    pub fn left_fmt(&mut self, args: fmt::Arguments<'_>) {
        self.buf.fill(b' ');
        let mut w = BufWriter::new(&mut self.buf);
        let _ = w.write_fmt(args);
        self.flush_line();
    }

    pub fn center_str(&mut self, s: &str) {
        self.buf.fill(b' ');
        let bytes = s.as_bytes();
        let n = bytes.len().min(80);
        let start = 40usize.saturating_sub(n >> 1).min(80 - n);
        self.buf[start..start + n].copy_from_slice(&bytes[..n]);
        self.flush_line();
    }

    #[allow(dead_code)]
    pub fn right_fmt(&mut self, args: fmt::Arguments<'_>) {
        let mut tmp = [0u8; 80];
        let mut w = BufWriter::new(&mut tmp);
        let _ = w.write_fmt(args);
        let n = w.pos.min(80);
        self.buf.fill(b' ');
        self.buf[80 - n..80].copy_from_slice(&tmp[..n]);
        self.flush_line();
    }
}
