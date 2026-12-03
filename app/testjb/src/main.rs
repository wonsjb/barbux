#![no_std]
#![no_main]

use core::ffi::{c_char, c_void};
use core::mem::size_of;
use core::ptr;

use barbux_libb::file::{close, read, write};
use barbux_libb::malloc::{free, malloc};
use barbux_libb::net::{inet_ntoa, socket, PaquetUdp, UDP};
use barbux_libb::println;

barbux_libb::entry!(main);

fn main() -> i32 {
    let msg = b"bonjour les gens\n";
    unsafe {
        write(1, msg.as_ptr() as *const c_char, msg.len() as i32);
    }

    let pkt_sz = size_of::<PaquetUdp>() + 0x1000;
    let paquet = unsafe { malloc(pkt_sz) } as *mut PaquetUdp;
    if paquet.is_null() {
        println!("testjb: out of memory");
        return -1;
    }

    let fd = unsafe { socket(UDP, 5556) };
    if fd < 0 {
        println!("testjb: socket(UDP, 5556) returned {}", fd);
        unsafe {
            free(paquet as *mut c_void);
        }
        return 0;
    }

    let n = unsafe { read(fd, paquet as *mut c_char, pkt_sz as i32) };
    if n > 0 {
        let mut ip_buf = [0 as c_char; 50];
        let mut ip_str_buf = [0u8; 50];
        let ip = unsafe { (*paquet).ip };
        let port = unsafe { (*paquet).port };
        unsafe {
            inet_ntoa(ip, ip_buf.as_mut_ptr());
        }
        let mut ip_len = 0usize;
        while ip_len < 49 && ip_buf[ip_len] != 0 {
            ip_str_buf[ip_len] = ip_buf[ip_len] as u8;
            ip_len += 1;
        }
        let ip_s = core::str::from_utf8(&ip_str_buf[..ip_len]).unwrap_or("0.0.0.0");
        println!("recu {} octets de {} port {}", n, ip_s, port);

        let reply = b"petite reponse bien cosy pour une requete udp...\n\0";
        unsafe {
            let data_ptr = (&raw mut (*paquet).data) as *mut u8;
            ptr::copy_nonoverlapping(reply.as_ptr(), data_ptr, reply.len());
            (*paquet).taille = reply.len() as u16;
            write(fd, paquet as *const c_char, reply.len() as i32);
        }
    }

    unsafe {
        close(fd);
        free(paquet as *mut c_void);
    }
    0
}
