use core::ffi::{c_char, c_void};
use core::mem::{size_of, zeroed};
use core::ptr;

use barbux_libb::console::{console_create, getconsole, writestring};
use barbux_libb::file::{
    close, open, read, write, ERR_FLIMIT, ERR_FNOF, ERR_INVFILE, ERR_NODISK, ERR_NOFAT, O_RDONLY,
    O_WRONLY, VfsFichier,
};
use barbux_libb::malloc::{free, malloc};
use barbux_libb::mem::getmemalloc;
use barbux_libb::misc::{gettime, uptime};
use barbux_libb::print;
use barbux_libb::println;
use barbux_libb::process::{exec, getprocesses, kill, quit, ProcInfo};

use crate::ShellState;

fn get_param(cmd: &[u8], idx: usize) -> Option<&[u8]> {
    cmd.split(|&b| b == b' ').filter(|s| !s.is_empty()).nth(idx)
}

fn c_bytes_as_str(buf: &[c_char]) -> &str {
    let mut len = 0;
    while len < buf.len() && buf[len] != 0 {
        len += 1;
    }
    let bytes = unsafe { core::slice::from_raw_parts(buf.as_ptr() as *const u8, len) };
    core::str::from_utf8(bytes).unwrap_or("")
}

fn parse_i32(bytes: &[u8]) -> Option<i32> {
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

fn join_path(cur_dir: &[u8], param: &[u8], out: &mut [u8; 255]) -> usize {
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

fn make_cstr(bytes: &[u8], out: &mut [u8; 255]) -> *const c_char {
    let len = bytes.len().min(254);
    out[..len].copy_from_slice(&bytes[..len]);
    out[len] = 0;
    out.as_ptr() as *const c_char
}

fn report_open_err(f: i32) {
    match f {
        ERR_NODISK => println!("Erreur disque : Pas de disquette"),
        ERR_NOFAT => println!("Erreur disque : Disquette non Fat12"),
        ERR_FNOF => println!("Erreur disque : Fichier non trouve"),
        ERR_FLIMIT => println!("Erreur disque : Trop de fichiers ouverts"),
        ERR_INVFILE => println!("Erreur disque : Nom de fichier invalide"),
        -6 => println!("Erreur disque : Plus de Vortex libres"),
        _ => println!("Erreur disque : {}", f),
    }
}

pub fn chelp() {
    println!("Commandes: ls, cd, wd, cat, exec, ps, mem, kill, cls, getti, upti, touch, append, hello, exit");
}

pub fn chello() {
    unsafe {
        let p = malloc(50) as *mut u8;
        println!("Le pointeur mallogue est en 0x{:08x}", p as usize);
        if !p.is_null() {
            let msg = b"Bonjour, je suis le shell de Barbux\n\0";
            ptr::copy_nonoverlapping(msg.as_ptr(), p, msg.len());
            writestring(p as *const c_char, (msg.len() - 1) as i32);
            free(p as *mut c_void);
        }
    }
}

pub fn cgettime() {
    println!("Temps de vie du shell: {} s", unsafe { gettime() });
}

pub fn cuptime() {
    println!("uptime: {} s", unsafe { uptime() });
}

pub fn copen() {
    let i = unsafe { open(c"/fille".as_ptr(), O_RDONLY) };
    println!("open a revoye {} !", i);
    if i >= 0 {
        unsafe {
            close(i);
        }
    }
}

pub fn cread(line: &[u8]) {
    let Some(param) = get_param(line, 1) else {
        println!("Parametre requis : Parametre numerique requis");
        return;
    };
    let fd = parse_i32(param).unwrap_or(0);
    let mut buf = [0u8; 1050];
    let n = unsafe { read(fd, buf.as_mut_ptr() as *mut c_char, buf.len() as i32) };
    println!("read de {} : valeur renvoye : {}", fd, n);
    if n > 0 {
        unsafe {
            writestring(buf.as_ptr() as *const c_char, n);
        }
    }
}

pub fn cexec(state: &ShellState, line: &[u8]) {
    let Some(param) = get_param(line, 1) else {
        println!("Parametre requis : Nom de l'executable requis");
        return;
    };
    let mut path_buf = [0u8; 255];
    join_path(state.cur_dir_bytes(), param, &mut path_buf);

    let (con, block) = match get_param(line, 2) {
        Some(b"new") => {
            print!("Nouvelle console...\n");
            (unsafe { console_create() }, 0)
        }
        _ => (unsafe { getconsole() }, 1),
    };
    unsafe {
        exec(path_buf.as_ptr() as *const c_char, con, block);
    }
}

pub fn ckill(line: &[u8]) {
    let Some(param) = get_param(line, 1) else {
        println!("Parametre requis : Parametre numerique requis");
        return;
    };
    let Some(pid) = parse_i32(param) else {
        println!("Mauvais parametre");
        return;
    };
    if pid < 100 {
        println!("Mauvais parametre : pid < 100");
        return;
    }
    println!("On tue le processus {}", pid);
    unsafe {
        kill(pid);
    }
}

pub fn cls(state: &ShellState, line: &[u8]) {
    let mut path_buf = [0u8; 255];
    let target = match get_param(line, 1) {
        Some(arg) => {
            join_path(state.cur_dir_bytes(), arg, &mut path_buf);
            path_buf.as_ptr() as *const c_char
        }
        None => make_cstr(state.cur_dir_bytes(), &mut path_buf),
    };

    let f = unsafe { open(target, O_RDONLY) };
    if f < 0 {
        report_open_err(f);
        return;
    }

    let mut vf: VfsFichier = unsafe { zeroed() };
    let entry_sz = size_of::<VfsFichier>() as i32;
    let mut total_size: i32 = 0;
    let mut count: i32 = 0;

    while unsafe { read(f, (&raw mut vf) as *mut c_char, entry_sz) } == entry_sz {
        let name = c_bytes_as_str(&vf.nom);
        print!("\x1b\x0b{}", name);
        let mut col = name.len();
        while col < 17 {
            print!(" ");
            col += 1;
        }
        let mut sz_buf = [0u8; 24];
        let sz_len = format_u32(vf.taille as u32, &mut sz_buf);
        print!("\x1b\x07");
        let sz_str = core::str::from_utf8(&sz_buf[..sz_len]).unwrap_or("0");
        print!("{}", sz_str);
        col = 17 + sz_len;
        while col < 27 {
            print!(" ");
            col += 1;
        }
        println!(
            "{}/{}/{}",
            vf.datemodif.jour as u8, vf.datemodif.mois as u8, vf.datemodif.annee
        );
        total_size += vf.taille;
        count += 1;
    }

    unsafe {
        close(f);
    }
    println!("     Total: {} fichiers", count);
    println!("            {} octets", total_size);
}

fn format_u32(mut v: u32, out: &mut [u8; 24]) -> usize {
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

pub fn ccd(state: &mut ShellState, line: &[u8]) {
    let Some(param) = get_param(line, 1) else {
        return;
    };

    if param == b".." {
        let mut n = state.cur_dir_len;
        if n > 1 {
            loop {
                n -= 1;
                if state.cur_dir[n] == b'/' || n == 0 {
                    break;
                }
            }
            if n == 0 {
                state.cur_dir[0] = b'/';
                state.cur_dir[1] = 0;
                state.cur_dir_len = 1;
            } else {
                state.cur_dir[n] = 0;
                state.cur_dir_len = n;
            }
        }
        return;
    }

    if param == b"/" {
        state.cur_dir[0] = b'/';
        state.cur_dir[1] = 0;
        state.cur_dir_len = 1;
        return;
    }

    if param.starts_with(b"/") {
        let trimmed = param.trim_ascii_end();
        let trimmed = if trimmed.len() > 1 {
            trimmed.strip_suffix(b"/").unwrap_or(trimmed)
        } else {
            trimmed
        };
        let mut path_buf = [0u8; 255];
        let ptr = make_cstr(trimmed, &mut path_buf);
        let f = unsafe { open(ptr, O_RDONLY) };
        if f < 0 {
            println!("Fichier non trouve");
            return;
        }
        unsafe {
            close(f);
        }
        let len = trimmed.len().min(254);
        state.cur_dir[..len].copy_from_slice(&trimmed[..len]);
        state.cur_dir[len] = 0;
        state.cur_dir_len = len;
        return;
    }

    let mut dir_buf = [0u8; 255];
    let dir_ptr = make_cstr(state.cur_dir_bytes(), &mut dir_buf);
    let f = unsafe { open(dir_ptr, O_RDONLY) };
    if f < 0 {
        report_open_err(f);
        return;
    }

    let mut vf: VfsFichier = unsafe { zeroed() };
    let entry_sz = size_of::<VfsFichier>() as i32;
    let param_str = core::str::from_utf8(param).unwrap_or("");

    while unsafe { read(f, (&raw mut vf) as *mut c_char, entry_sz) } >= 1 {
        if c_bytes_as_str(&vf.nom) == param_str {
            if vf.taille == 0 {
                if state.cur_dir[state.cur_dir_len - 1] != b'/' && state.cur_dir_len < 254 {
                    state.cur_dir[state.cur_dir_len] = b'/';
                    state.cur_dir_len += 1;
                }
                let copy_len = param.len().min(254 - state.cur_dir_len);
                state.cur_dir[state.cur_dir_len..state.cur_dir_len + copy_len]
                    .copy_from_slice(&param[..copy_len]);
                state.cur_dir_len += copy_len;
                state.cur_dir[state.cur_dir_len] = 0;
                unsafe {
                    close(f);
                }
                return;
            } else {
                print!("Ce fichier n'est pas un repertoire");
                unsafe {
                    close(f);
                }
                return;
            }
        }
    }

    println!("Fichier non trouve");
    unsafe {
        close(f);
    }
}

pub fn ccat(state: &ShellState, line: &[u8]) {
    let Some(param) = get_param(line, 1) else {
        println!("Parametre requis");
        return;
    };
    let mut file_buf = [0u8; 255];
    let len = join_path(state.cur_dir_bytes(), param, &mut file_buf);
    let file_str = core::str::from_utf8(&file_buf[..len]).unwrap_or("");
    println!("On ouvre le fichier {}", file_str);

    let f = unsafe { open(file_buf.as_ptr() as *const c_char, O_RDONLY) };
    if f < 0 {
        report_open_err(f);
        return;
    }

    let mut buf = [0u8; 512];
    loop {
        let out = unsafe { read(f, buf.as_mut_ptr() as *mut c_char, buf.len() as i32) };
        if out <= 0 {
            break;
        }
        unsafe {
            writestring(buf.as_ptr() as *const c_char, out.min(buf.len() as i32));
        }
    }
    unsafe {
        close(f);
    }
}

pub fn cmem() {
    let mem = unsafe { getmemalloc() };
    println!("Memoire: {} pages allouees, soit {} ko alloues", mem, mem * 4);
}

pub fn cps() {
    let mut pi: [ProcInfo; 32] = unsafe { zeroed() };
    let nb_mem = unsafe { getprocesses(ptr::null_mut()) }.clamp(0, 32) as usize;
    if nb_mem > 0 {
        unsafe {
            getprocesses(pi.as_mut_ptr());
        }
    }

    print!("Liste des processus:\n");
    print!("pid  uid  priority time console state\n\n");

    for proc_info in &pi[..nb_mem] {
        if proc_info.console < 0 || proc_info.console > 100 {
            print!(
                "{}  {}    {}      {}   x  ",
                proc_info.pid, proc_info.uid, proc_info.priority, proc_info.time
            );
        } else {
            print!(
                "{}  {}    {}      {}   {}  ",
                proc_info.pid, proc_info.uid, proc_info.priority, proc_info.time, proc_info.console
            );
        }
        let st = match proc_info.state {
            0 => "RUNNING",
            1 => "STOPPED",
            2 => "SLEEPING",
            3 => "UNINTERRUPTIBLE",
            4 => "MORT",
            5 => "SYSTEM_SLEEP",
            6 => "SYSTEM_WAKE",
            7 => "SYSTEM_TIMEOUT",
            _ => "UNKNOWN",
        };
        println!("{}", st);
    }
}

pub fn cquit() {
    println!("Au revoir...");
    unsafe {
        quit();
    }
}

pub fn ctouch(state: &ShellState, line: &[u8]) {
    let Some(param) = get_param(line, 1) else {
        println!("Parametre requis");
        return;
    };
    let mut file_buf = [0u8; 255];
    join_path(state.cur_dir_bytes(), param, &mut file_buf);
    let f = unsafe { open(file_buf.as_ptr() as *const c_char, O_WRONLY) };
    if f >= 0 {
        unsafe {
            close(f);
        }
    }
}

pub fn cappend(state: &ShellState, line: &[u8]) {
    let Some(param) = get_param(line, 1) else {
        return;
    };
    let mut file_buf = [0u8; 255];
    join_path(state.cur_dir_bytes(), param, &mut file_buf);
    let f = unsafe { open(file_buf.as_ptr() as *const c_char, O_RDONLY) };
    if f < 0 {
        report_open_err(f);
        return;
    }
    println!("Fichier ouvert");
    if let Some(word) = get_param(line, 2) {
        println!("Ajout du mot");
        unsafe {
            write(f, word.as_ptr() as *const c_char, word.len() as i32);
        }
    }
    unsafe {
        close(f);
    }
}
