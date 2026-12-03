#![no_std]
#![no_main]

use core::ffi::c_char;

use barbux_libb::file::{close, read, write};
use barbux_libb::net::{inet_ntoa, socket, tcp_accept, TcpAddr, TCP_SERVEUR};
use barbux_libb::println;

barbux_libb::entry!(main);

fn format_ip(ip: u32, buf: &mut [u8; 50]) -> &str {
    let mut cbuf = [0 as c_char; 50];
    unsafe {
        inet_ntoa(ip, cbuf.as_mut_ptr());
    }
    let mut len = 0usize;
    while len < 49 && cbuf[len] != 0 {
        buf[len] = cbuf[len] as u8;
        len += 1;
    }
    core::str::from_utf8(&buf[..len]).unwrap_or("0.0.0.0")
}

fn main() -> i32 {
    let listen_fd = unsafe { socket(TCP_SERVEUR, 5557) };
    if listen_fd < 0 {
        println!("tcpecho: socket(TCP_SERVEUR, 5557) failed ({})", listen_fd);
        return -1;
    }

    println!("tcpecho: listening on TCP port 5557");

    let mut io_buf = [0u8; 2048];
    let mut ip_str_buf = [0u8; 50];

    loop {
        let mut peer = TcpAddr {
            ip: 0,
            port: 0,
            _pad: 0,
        };
        let client_fd = unsafe { tcp_accept(listen_fd, &raw mut peer) };
        if client_fd < 0 {
            continue;
        }

        let ip_s = format_ip(peer.ip, &mut ip_str_buf);
        println!("tcpecho: accepted {}:{}", ip_s, peer.port);

        let mut total_echoed: usize = 0;
        loop {
            let n = unsafe { read(client_fd, io_buf.as_mut_ptr() as *mut c_char, io_buf.len() as i32) };
            if n <= 0 {
                break;
            }
            let chunk = (n as usize).min(io_buf.len());
            let mut off = 0usize;
            let mut write_ok = true;
            while off < chunk {
                let w = unsafe {
                    write(
                        client_fd,
                        io_buf.as_ptr().add(off) as *const c_char,
                        (chunk - off) as i32,
                    )
                };
                if w <= 0 {
                    write_ok = false;
                    break;
                }
                off += w as usize;
                total_echoed += w as usize;
            }
            if !write_ok {
                break;
            }
        }

        unsafe {
            close(client_fd);
        }
        let ip_s = format_ip(peer.ip, &mut ip_str_buf);
        println!("tcpecho: closed {}:{} (echoed {} bytes)", ip_s, peer.port, total_echoed);
    }
}
