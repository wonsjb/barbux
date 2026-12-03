#![no_std]
#![no_main]

use core::ffi::c_char;
use core::ptr;

use barbux_libb::console::console_create;
use barbux_libb::file::{close, mount, open, read, O_RDONLY};
use barbux_libb::net::add_ip;
use barbux_libb::println;
use barbux_libb::process::exec;

mod parser;

use parser::{parse_init_script, InitAction};

barbux_libb::entry!(main);

fn copy_cstr<const N: usize>(dst: &mut [u8; N], src: &[u8]) -> *const c_char {
    let len = src.len().min(N - 1);
    dst[..len].copy_from_slice(&src[..len]);
    dst[len] = 0;
    dst.as_ptr() as *const c_char
}

fn opt_cstr<const N: usize>(dst: &mut [u8; N], src: Option<&[u8]>) -> *const c_char {
    match src {
        Some(bytes) => copy_cstr(dst, bytes),
        None => ptr::null(),
    }
}

fn run_action(action: InitAction<'_>) {
    match action {
        InitAction::ConsoleCreate => unsafe {
            console_create();
        },
        InitAction::AddIp {
            sub,
            dev,
            id,
            ip_packed,
            octets,
        } => {
            let mut dev_buf = [0u8; 64];
            let mut sub_buf = [0u8; 64];
            let dev_ptr = opt_cstr(&mut dev_buf, dev);
            let sub_ptr = copy_cstr(&mut sub_buf, sub);
            unsafe {
                add_ip(dev_ptr, sub_ptr, id, ip_packed);
            }
            let sub_str = core::str::from_utf8(sub).unwrap_or("net");
            println!(
                "Ip added : {} => {}.{}.{}.{}",
                sub_str, octets[0], octets[1], octets[2], octets[3]
            );
        }
        InitAction::Mount {
            fs,
            module,
            path,
            option,
        } => {
            let mut fs_buf = [0u8; 255];
            let mut mod_buf = [0u8; 255];
            let mut path_buf = [0u8; 255];
            let mut opt_buf = [0u8; 255];
            let fs_ptr = copy_cstr(&mut fs_buf, fs);
            let mod_ptr = opt_cstr(&mut mod_buf, module);
            let path_ptr = opt_cstr(&mut path_buf, path);
            let opt_ptr = opt_cstr(&mut opt_buf, option);
            unsafe {
                mount(fs_ptr, mod_ptr, path_ptr, opt_ptr);
            }
        }
        InitAction::Exec { path, console } => {
            let mut path_buf = [0u8; 255];
            let path_ptr = copy_cstr(&mut path_buf, path);
            let ret = unsafe { exec(path_ptr, console, 0) };
            if ret < 0 {
                let pstr = core::str::from_utf8(path).unwrap_or("?");
                println!("init: execution of {} failed: {}", pstr, ret);
            }
        }
        InitAction::UnknownSection(sec_name) => {
            let s = core::str::from_utf8(sec_name).unwrap_or("?");
            println!("Error : {} section unknown. Can't continue.", s);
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

    parse_init_script(&buf[..total], run_action);

    0
}
