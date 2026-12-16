#![no_std]
#![no_main]

use core::ffi::c_char;

use barbux_libb::file::{close, read, write};
use barbux_libb::net::{inet_ntoa, socket, tcp_accept, TcpAddr, TCP_SERVEUR};
use barbux_libb::println;

mod http;

const INDEX_HTML: &[u8] = include_bytes!("../index.html");
const HTTP_PORT: u16 = 80;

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

fn write_all(fd: i32, data: &[u8]) -> bool {
    let mut off = 0usize;
    while off < data.len() {
        let w = unsafe {
            write(
                fd,
                data.as_ptr().add(off) as *const c_char,
                (data.len() - off) as i32,
            )
        };
        if w <= 0 {
            return false;
        }
        off += w as usize;
    }
    true
}

fn format_path_preview<'a>(path: &[u8], buf: &'a mut [u8; 24]) -> &'a str {
    let len = path.len().min(buf.len());
    for (i, &b) in path[..len].iter().enumerate() {
        buf[i] = if (0x20..=0x7e).contains(&b) { b } else { b'?' };
    }
    core::str::from_utf8(&buf[..len]).unwrap_or("-")
}

fn main() -> i32 {
    let listen_fd = unsafe { socket(TCP_SERVEUR, HTTP_PORT) };
    if listen_fd < 0 {
        println!("httpd: socket(TCP_SERVEUR, {}) failed ({})", HTTP_PORT, listen_fd);
        return -1;
    }

    println!("httpd: listening on HTTP port {}", HTTP_PORT);

    let mut req_buf = [0u8; 2048];
    let mut hdr_buf = [0u8; 320];
    let mut ip_str_buf = [0u8; 50];
    let mut path_buf = [0u8; 24];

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

        let mut used = 0usize;
        while used < req_buf.len() {
            let n = unsafe {
                read(
                    client_fd,
                    req_buf.as_mut_ptr().add(used) as *mut c_char,
                    (req_buf.len() - used) as i32,
                )
            };
            if n <= 0 {
                break;
            }
            used += (n as usize).min(req_buf.len() - used);
            if http::find_header_end(&req_buf[..used]).is_some() {
                break;
            }
        }

        if used == 0 {
            unsafe {
                close(client_fd);
            }
            continue;
        }

        let req = http::parse_request_line(&req_buf[..used]);
        let plan = http::route_request(req);
        let body = match plan.body {
            http::RouteBody::IndexHtml => INDEX_HTML,
            http::RouteBody::NotFoundHtml => http::NOT_FOUND_HTML,
            http::RouteBody::MethodNotAllowedHtml => http::METHOD_NOT_ALLOWED_HTML,
            http::RouteBody::BadRequestHtml => http::BAD_REQUEST_HTML,
        };

        if let Some(hdr_len) =
            http::format_response_headers(plan.status, http::CONTENT_TYPE_HTML, body.len(), &mut hdr_buf)
        {
            if write_all(client_fd, &hdr_buf[..hdr_len]) && plan.send_body {
                let _ = write_all(client_fd, body);
            }
        }

        unsafe {
            close(client_fd);
        }

        let (method_s, path_s) = match req {
            Some(r) => (r.method.as_str(), format_path_preview(r.path, &mut path_buf)),
            None => ("-", "-"),
        };
        let sent_body_len = if plan.send_body { body.len() } else { 0 };
        let ip_s = format_ip(peer.ip, &mut ip_str_buf);
        println!(
            "httpd: {} {} -> {} ({} B) [{}]",
            method_s,
            path_s,
            plan.status.code(),
            sent_body_len,
            ip_s
        );
    }
}
