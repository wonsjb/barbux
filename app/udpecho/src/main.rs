#![no_std]
#![no_main]

use core::ffi::{c_char, c_void};
use core::mem::size_of;

use barbux_libb::file::{read, write};
use barbux_libb::malloc::{free, malloc};
use barbux_libb::net::{inet_ntoa, socket, PaquetUdp, UDP};
use barbux_libb::println;

barbux_libb::entry!(main);

fn main() -> i32 {
    let pkt_sz = size_of::<PaquetUdp>() + 0x1000;
    let paquet = unsafe { malloc(pkt_sz) } as *mut PaquetUdp;
    if paquet.is_null() {
        println!("udpecho: out of memory");
        return -1;
    }

    let fd = unsafe { socket(UDP, 5555) };
    if fd < 0 {
        println!("udpecho: socket(UDP, 5555) failed ({})", fd);
        unsafe {
            free(paquet as *mut c_void);
        }
        return -1;
    }

    println!("udpecho: listening on UDP port 5555");

    loop {
        let n = unsafe { read(fd, paquet as *mut c_char, pkt_sz as i32) };
        if n <= 0 {
            continue;
        }
        let payload_len = (unsafe { (*paquet).taille } as usize).min(0x1000);
        let ip = unsafe { (*paquet).ip };
        let port = unsafe { (*paquet).port };
        if payload_len > 0 {
            unsafe {
                write(fd, paquet as *const c_char, payload_len as i32);
            }
        }
        let mut ip_buf = [0 as c_char; 50];
        let mut ip_str_buf = [0u8; 50];
        unsafe {
            inet_ntoa(ip, ip_buf.as_mut_ptr());
        }
        let mut ip_len = 0usize;
        while ip_len < 49 && ip_buf[ip_len] != 0 {
            ip_str_buf[ip_len] = ip_buf[ip_len] as u8;
            ip_len += 1;
        }
        let ip_s = core::str::from_utf8(&ip_str_buf[..ip_len]).unwrap_or("0.0.0.0");
        println!("udpecho: echoed {} bytes from {}:{}", payload_len, ip_s, port);
    }
}
