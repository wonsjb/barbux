#![no_std]
#![no_main]

use core::ffi::c_char;

use barbux_libb::console::{getchar, keymap};
use barbux_libb::file::{close, open, read, O_RDONLY};
use barbux_libb::println;

barbux_libb::entry!(main);

fn name_to_byte(tok: &[u8]) -> Option<u8> {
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

fn map_token(tok: &[u8], dst: &mut u8) {
    if tok.len() == 1 {
        *dst = tok[0];
    } else if tok.len() > 1 {
        if let Some(b) = name_to_byte(tok) {
            *dst = b;
        }
    }
}

fn parse_line(line: &[u8], min: &mut [u8; 128], maj: &mut [u8; 128], altg: &mut [u8; 128]) -> bool {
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

fn parse_file(path: *const c_char, min: &mut [u8; 128], maj: &mut [u8; 128], altg: &mut [u8; 128]) -> bool {
    let f = unsafe { open(path, O_RDONLY) };
    if f < 0 {
        println!("Ouverture impossible ({})", f);
        return false;
    }

    let mut line = [0u8; 128];
    let mut idx = 0usize;
    let mut buf = [0u8; 512];
    'read_loop: loop {
        let n = unsafe { read(f, buf.as_mut_ptr() as *mut c_char, buf.len() as i32) };
        if n <= 0 {
            if idx > 0 {
                let _ = parse_line(&line[..idx], min, maj, altg);
            }
            break;
        }
        for &ch in &buf[..(n as usize).min(buf.len())] {
            if ch == b'\n' {
                let cont = parse_line(&line[..idx], min, maj, altg);
                idx = 0;
                if !cont {
                    break 'read_loop;
                }
            } else if idx < line.len() {
                line[idx] = ch;
                idx += 1;
            }
        }
    }

    unsafe {
        close(f);
    }
    true
}

fn main() -> i32 {
    let mut min = [0u8; 128];
    let mut maj = [0u8; 128];
    let mut altg = [0u8; 128];

    println!("Choix du clavier :");
    println!("1. fr-latin1");
    println!("2. us-latin1");

    let choix = unsafe { getchar(1) } as u8;
    let path = match choix {
        b'1' => c"/floppy/latin1.fr".as_ptr(),
        b'2' => c"/floppy/latin1.us".as_ptr(),
        _ => {
            println!("Choix incorrect");
            return -2;
        }
    };

    if !parse_file(path, &mut min, &mut maj, &mut altg) {
        return -1;
    }

    unsafe {
        keymap(
            min.as_ptr() as *const c_char,
            maj.as_ptr() as *const c_char,
            altg.as_ptr() as *const c_char,
        );
    }
    println!("Keymap chargee");
    0
}
