use core::ffi::{c_char, c_void};
use core::mem::size_of;
use core::ptr;

use barbux_bcurses::{
    lines, move_cur, mvaddch, mvaddnstr, mvchgat, refresh, ACS_RARROW, A_ALTCHARSET, A_BOLD,
    A_NORMAL,
};
use barbux_libb::file::{close, open, read, write, O_RDONLY, O_WRONLY};
use barbux_libb::malloc::{free, malloc, realloc};

pub const MAX_LINE_LENGTH: usize = 1024;

#[repr(C)]
#[derive(Copy, Clone)]
pub struct Line {
    pub pos: usize,
    pub len: usize,
    pub data: *mut u8,
}

pub struct BedFile {
    name: [u8; 256],
    name_len: usize,
    cur: usize,
    nbli: usize,
    cap: usize,
    lines: *mut Line,
    modified: bool,
    search: [u8; 80],
    search_len: usize,
}

impl Drop for BedFile {
    fn drop(&mut self) {
        unsafe {
            for i in 0..self.nbli {
                let d = (*self.lines.add(i)).data;
                if !d.is_null() {
                    free(d as *mut c_void);
                }
            }
            if !self.lines.is_null() {
                free(self.lines as *mut c_void);
            }
        }
    }
}

fn advance_vis_col(col: usize, b: u8) -> usize {
    if b == b'\t' {
        col + (8 - (col % 8))
    } else {
        col + 1
    }
}

fn visual_col_at(bytes: &[u8], byte_idx: usize, start_col: usize) -> usize {
    let mut col = start_col;
    for &b in bytes.iter().take(byte_idx) {
        col = advance_vis_col(col, b);
    }
    col
}

fn fit_byte_end(bytes: &[u8], start_col: usize, max_col: usize) -> usize {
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

fn line_bytes<'a>(line: &'a Line) -> &'a [u8] {
    if line.data.is_null() || line.len == 0 {
        &[]
    } else {
        unsafe { core::slice::from_raw_parts(line.data, line.len) }
    }
}

impl BedFile {
    pub fn open(path: &[u8]) -> Option<Self> {
        if path.is_empty() {
            return None;
        }
        let mut cpath = [0u8; 256];
        let plen = path.len().min(cpath.len() - 1);
        cpath[..plen].copy_from_slice(&path[..plen]);
        cpath[plen] = 0;

        let fd = unsafe { open(cpath.as_ptr() as *const c_char, O_RDONLY) };
        if fd < 0 {
            return None;
        }

        let mut bf = Self {
            name: cpath,
            name_len: plen,
            cur: 0,
            nbli: 0,
            cap: 0,
            lines: ptr::null_mut(),
            modified: false,
            search: [0; 80],
            search_len: 0,
        };

        let mut chunk = [0u8; 1024];
        let mut line_buf = [0u8; MAX_LINE_LENGTH];
        let mut line_len = 0usize;

        loop {
            let n = unsafe { read(fd, chunk.as_mut_ptr() as *mut c_char, chunk.len() as i32) };
            if n <= 0 {
                break;
            }
            for &b in &chunk[..(n as usize).min(chunk.len())] {
                if b == b'\n' {
                    let trimmed_len = if line_len > 0 && line_buf[line_len - 1] == b'\r' {
                        line_len - 1
                    } else {
                        line_len
                    };
                    if !bf.push_line(&line_buf[..trimmed_len]) {
                        unsafe {
                            close(fd);
                        }
                        return None;
                    }
                    line_len = 0;
                } else if line_len < MAX_LINE_LENGTH {
                    line_buf[line_len] = b;
                    line_len += 1;
                }
            }
        }

        if line_len > 0 {
            let trimmed_len = if line_buf[line_len - 1] == b'\r' {
                line_len - 1
            } else {
                line_len
            };
            let _ = bf.push_line(&line_buf[..trimmed_len]);
        }

        unsafe {
            close(fd);
        }
        Some(bf)
    }

    fn push_line(&mut self, bytes: &[u8]) -> bool {
        unsafe {
            if self.nbli >= self.cap {
                let new_cap = if self.cap == 0 { 64 } else { self.cap * 2 };
                let new_ptr = realloc(
                    self.lines as *mut c_void,
                    new_cap * size_of::<Line>(),
                ) as *mut Line;
                if new_ptr.is_null() {
                    return false;
                }
                self.lines = new_ptr;
                self.cap = new_cap;
            }
            let alloc_sz = bytes.len().max(1);
            let data = malloc(alloc_sz) as *mut u8;
            if data.is_null() {
                return false;
            }
            if !bytes.is_empty() {
                ptr::copy_nonoverlapping(bytes.as_ptr(), data, bytes.len());
            }
            *self.lines.add(self.nbli) = Line {
                pos: 0,
                len: bytes.len(),
                data,
            };
            self.nbli += 1;
        }
        true
    }

    pub fn name_str(&self) -> &str {
        core::str::from_utf8(&self.name[..self.name_len]).unwrap_or("")
    }

    pub fn nbli(&self) -> usize {
        self.nbli
    }

    pub fn cur_1based(&self) -> usize {
        self.cur + 1
    }

    pub fn cur_0based(&self) -> usize {
        self.cur
    }

    pub fn is_modified(&self) -> bool {
        self.modified
    }

    pub fn jump(&mut self, delta: i32) -> usize {
        let next = (self.cur as i32).saturating_add(delta);
        self.cur = next.clamp(0, self.nbli as i32) as usize;
        self.cur + 1
    }

    pub fn file_goto(&mut self, line0: usize) -> usize {
        self.cur = line0.min(self.nbli);
        self.cur + 1
    }

    pub fn set_search(&mut self, pat: &[u8]) {
        let len = pat.len().min(self.search.len());
        self.search[..len].copy_from_slice(&pat[..len]);
        self.search_len = len;
    }

    pub fn find_next(&mut self, include_cur_pos: bool) -> bool {
        if self.search_len == 0 || self.cur >= self.nbli {
            return false;
        }
        let pat = &self.search[..self.search_len];
        let saved_cur = self.cur;

        unsafe {
            let cur_line = &mut *self.lines.add(self.cur);
            let cur_bytes = core::slice::from_raw_parts(cur_line.data, cur_line.len);
            let start_off = if include_cur_pos {
                cur_line.pos
            } else {
                cur_line.pos + 1
            };
            if start_off < cur_bytes.len() {
                if let Some(pos) = cur_bytes[start_off..]
                    .windows(pat.len())
                    .position(|w| w == pat)
                {
                    cur_line.pos = start_off + pos;
                    return true;
                }
            }

            let mut idx = self.cur + 1;
            while idx < self.nbli {
                let line = &mut *self.lines.add(idx);
                let bytes = core::slice::from_raw_parts(line.data, line.len);
                if let Some(pos) = bytes.windows(pat.len()).position(|w| w == pat) {
                    line.pos = pos;
                    self.cur = idx;
                    return true;
                }
                idx += 1;
            }
        }

        self.cur = saved_cur;
        false
    }

    pub fn write_file(&mut self) -> bool {
        let fd = unsafe { open(self.name.as_ptr() as *const c_char, O_WRONLY) };
        if fd < 0 {
            return false;
        }
        unsafe {
            for i in 0..self.nbli {
                let line = &*self.lines.add(i);
                if line.len > 0 && !line.data.is_null() {
                    write(fd, line.data as *const c_char, line.len as i32);
                }
                let nl = b'\n';
                write(fd, (&raw const nl) as *const c_char, 1);
            }
            close(fd);
        }
        self.modified = false;
        true
    }

    pub fn aff_file(&self) -> usize {
        let max_rows = (lines() - 2).max(0) as usize;
        let mut row = 0usize;
        let mut li_idx = self.cur;
        let pat = if self.search_len > 0 {
            Some(&self.search[..self.search_len])
        } else {
            None
        };

        while row < max_rows && li_idx < self.nbli {
            let line = unsafe { &*self.lines.add(li_idx) };
            let text = line_bytes(line);
            let mut offset = 0usize;
            let mut first_row = true;

            loop {
                if row >= max_rows {
                    break;
                }
                let start_col = if first_row {
                    0usize
                } else {
                    mvaddch(row as i32, 0, ACS_RARROW);
                    mvchgat(row as i32, 0, 1, A_ALTCHARSET, 2);
                    1usize
                };

                let rem = &text[offset..];
                let take = if rem.is_empty() {
                    0
                } else {
                    fit_byte_end(rem, start_col, 80)
                };
                let seg = &rem[..take];
                if !seg.is_empty() {
                    mvaddnstr(row as i32, start_col as i32, seg, seg.len() as i32);
                }

                if let Some(p) = pat {
                    let seg_start = offset;
                    let seg_end = offset + take;
                    let mut search_from = 0usize;
                    while search_from + p.len() <= text.len() {
                        let Some(rel) = text[search_from..].windows(p.len()).position(|w| w == p)
                        else {
                            break;
                        };
                        let m_start = search_from + rel;
                        let m_end = m_start + p.len();
                        if m_end > seg_start && m_start < seg_end {
                            let ov_start = m_start.max(seg_start) - seg_start;
                            let ov_end = m_end.min(seg_end) - seg_start;
                            let vis_x = visual_col_at(seg, ov_start, start_col);
                            let vis_end = visual_col_at(seg, ov_end, start_col);
                            let vis_w = vis_end.saturating_sub(vis_x);
                            if vis_w > 0 && vis_x < 80 {
                                mvchgat(row as i32, vis_x as i32, vis_w as i32, A_BOLD, 3);
                            }
                        }
                        search_from = m_start + 1;
                    }
                }

                row += 1;
                offset += take;
                first_row = false;
                if offset >= text.len() {
                    break;
                }
            }

            li_idx += 1;
        }

        while row < max_rows {
            mvaddch(row as i32, 0, b'>' as i32);
            mvchgat(row as i32, 0, 1, A_NORMAL, 2);
            row += 1;
        }

        refresh();
        if self.cur >= self.nbli {
            move_cur(0, 0);
            return 0;
        }
        let cur_line = unsafe { &*self.lines.add(self.cur) };
        let cur_bytes = line_bytes(cur_line);
        let vis_col = visual_col_at(cur_bytes, cur_line.pos.min(cur_bytes.len()), 0).min(79);
        move_cur(0, vis_col as i32);
        vis_col
    }
}
