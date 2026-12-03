#![no_std]
#![no_main]

mod commands;

use core::ffi::c_char;

use barbux_libb::console::{clear, getchar, putchar};
use barbux_libb::file::{close, open, read, O_RDONLY};
use barbux_libb::print;
use barbux_libb::println;
use barbux_libb::process::setuid;
use barbux_libb::string::crypt;

barbux_libb::entry!(main);

const CMD_CAP: usize = 255;

pub struct ShellState {
    pub cur_dir: [u8; 255],
    pub cur_dir_len: usize,
    pub user: [u8; 100],
    pub user_len: usize,
}

impl ShellState {
    fn new() -> Self {
        let mut s = Self {
            cur_dir: [0; 255],
            cur_dir_len: 1,
            user: [0; 100],
            user_len: 4,
        };
        s.cur_dir[0] = b'/';
        s.user[..4].copy_from_slice(b"root");
        s
    }

    pub fn cur_dir_bytes(&self) -> &[u8] {
        &self.cur_dir[..self.cur_dir_len]
    }

    pub fn cur_dir_str(&self) -> &str {
        core::str::from_utf8(self.cur_dir_bytes()).unwrap_or("/")
    }

    pub fn user_str(&self) -> &str {
        core::str::from_utf8(&self.user[..self.user_len]).unwrap_or("root")
    }
}

fn read_line(buf: &mut [u8; CMD_CAP], hidden: bool) -> usize {
    let mut pos = 0usize;
    loop {
        let c = unsafe { getchar(1) } as u8;
        match c {
            b'\n' => {
                buf[pos] = 0;
                return pos;
            }
            127 => {
                if pos > 0 {
                    unsafe {
                        putchar(127);
                    }
                    pos -= 1;
                    buf[pos] = 0;
                }
            }
            _ => {
                unsafe {
                    if hidden {
                        putchar(b'*' as c_char);
                    } else {
                        putchar(c as c_char);
                    }
                }
                if pos < CMD_CAP - 1 {
                    buf[pos] = c;
                    pos += 1;
                    buf[pos] = 0;
                }
            }
        }
    }
}

fn parse_uid(bytes: &[u8]) -> Option<i32> {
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

fn login(state: &mut ShellState) {
    let f = unsafe { open(c"/floppy/passwd".as_ptr(), O_RDONLY) };
    if f < 0 {
        print!("\x1b{}Pas de fichier de passwords\x1b\x07\n\n", (5 * 12 + 11) as u8 as char);
        state.user[..4].copy_from_slice(b"root");
        state.user_len = 4;
        return;
    }

    let mut fpass = [0u8; 500];
    let size = unsafe { read(f, fpass.as_mut_ptr() as *mut c_char, fpass.len() as i32) };
    unsafe {
        close(f);
    }
    if size <= 0 {
        state.user[..4].copy_from_slice(b"root");
        state.user_len = 4;
        return;
    }
    let passwd_data = &fpass[..size as usize];

    let mut user_buf = [0u8; CMD_CAP];
    let mut pass_buf = [0u8; CMD_CAP];

    loop {
        print!("Login: ");
        let ulen = read_line(&mut user_buf, false);

        print!("\n\nPassword: ");
        let plen = read_line(&mut pass_buf, true);
        unsafe {
            crypt(pass_buf.as_mut_ptr() as *mut c_char);
        }

        let want_user = &user_buf[..ulen];
        let want_hash = &pass_buf[..plen];
        let mut matched_uid: Option<i32> = None;

        for line in passwd_data.split(|&b| b == b'\n') {
            let line = line.strip_suffix(b"\r").unwrap_or(line);
            if line.is_empty() {
                continue;
            }
            let mut parts = line.splitn(3, |&b| b == b':');
            let (Some(u), Some(h), Some(uid_bytes)) = (parts.next(), parts.next(), parts.next())
            else {
                continue;
            };
            if u == want_user && h == want_hash {
                if let Some(uid) = parse_uid(uid_bytes) {
                    matched_uid = Some(uid);
                    break;
                }
            }
        }

        if let Some(uid) = matched_uid {
            print!("\n\n");
            let copy_len = ulen.min(state.user.len() - 1);
            state.user[..copy_len].copy_from_slice(&want_user[..copy_len]);
            state.user[copy_len] = 0;
            state.user_len = copy_len;
            unsafe {
                setuid(uid);
            }
            return;
        }
        print!("\n\nAcces refuse\n");
    }
}

fn trim_cmd(src: &[u8], out: &mut [u8; CMD_CAP]) -> usize {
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

fn write_prompt(state: &ShellState) {
    print!("{}@barbux{} # ", state.user_str(), state.cur_dir_str());
}

fn main() -> i32 {
    println!("Barbux Shell v0.4\n\n");

    let mut state = ShellState::new();
    login(&mut state);
    write_prompt(&state);

    let mut raw = [0u8; CMD_CAP];
    let mut cmd = [0u8; CMD_CAP];

    loop {
        let len = read_line(&mut raw, false);
        unsafe {
            putchar(b'\n' as c_char);
        }
        let trimmed_len = trim_cmd(&raw[..len], &mut cmd);
        let line = &cmd[..trimmed_len];
        let first_word = line.split(|&b| b == b' ').next().unwrap_or(b"");

        match first_word {
            b"help" => commands::chelp(),
            b"hello" => commands::chello(),
            b"getti" | b"gettime" => commands::cgettime(),
            b"upti" | b"uptime" => commands::cuptime(),
            b"open" => commands::copen(),
            b"read" => commands::cread(line),
            b"exec" => commands::cexec(&state, line),
            b"kill" => commands::ckill(line),
            b"ls" => commands::cls(&state, line),
            b"cd" => commands::ccd(&mut state, line),
            b"cat" => commands::ccat(&state, line),
            b"mem" => commands::cmem(),
            b"ps" => commands::cps(),
            b"exit" => commands::cquit(),
            b"cls" => unsafe { clear() },
            b"wd" => println!("{}", state.cur_dir_str()),
            b"touch" => commands::ctouch(&state, line),
            b"append" => commands::cappend(&state, line),
            b"" => {}
            _ => {}
        }

        unsafe {
            putchar(b'\n' as c_char);
        }
        write_prompt(&state);
    }
}
