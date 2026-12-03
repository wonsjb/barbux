use core::cmp::min;
use core::ffi::{c_char, c_int, c_uint, c_void};
use core::mem::size_of;
use core::ptr;

use crate::arch::x86_32::{get_system_cr3, irq_disable, irq_restore, set_cr3};
use crate::drivers::console::printk;
use crate::drivers::net::ip::{get_ip_dev, send_over_ip};
use crate::drivers::net::tcp_proto::{
    encode_tcp_segment, parse_tcp_segment, seq_ge, verify_tcp_checksum, TcpConn, TcpHeader,
    TcpState, TCP_ACK, TCP_FIN, TCP_MSS, TCP_PSH, TCP_RST, TCP_SYN,
};
use crate::ffi::{
    Fichier, FileStruct, IpDev, TcpAddr, IOCTL_TCP_ACCEPT, IOCTL_TCP_CONNECT, ONE_READ,
    TCP_PROTOCOL,
};
use crate::fs::fichier::get_first_libre;
use crate::klib::file::{creer_file, destroy_file, file_read, file_read_nobloc, file_write};
use crate::klib::mem::{memcpy, memset};
use crate::mm::kalloc::{kalloc, kfree};
use crate::mm::memzone::mm_get_phys_cr3;
use crate::process::{go_to_sleep, wake};
use crate::scheduler::{current, jiffies};
use crate::syscall::is_valid_user_range;

const RX_BUF_CAP: usize = 8192;
const TX_SEG_CAP: usize = 2048;
const TX_STAGE_OFF: usize = TX_SEG_CAP;
const TX_TOTAL_CAP: usize = 4096;
const TX_CHUNK_MAX: usize = 1400;
const EPHEMERAL_MIN: u16 = 49152;
const EPHEMERAL_MAX: u16 = 65534;

#[repr(C)]
struct TcpSocket {
    conn: TcpConn,
    local_ip: u32,
    local_port: u16,
    remote_ip: u32,
    remote_port: u16,
    rx_buf: *mut u8,
    rx_head: usize,
    rx_len: usize,
    rx_waiter_pid: c_int,
    tx_waiter_pid: c_int,
    tx_buf: *mut u8,
    parent_listen: *mut TcpSocket,
    accept_queue: *mut FileStruct,
    closed_by_user: bool,
    next: *mut TcpSocket,
}

static mut LIST_TCP_SOCKETS: *mut TcpSocket = ptr::null_mut();
static mut NEXT_EPHEMERAL_PORT: u16 = EPHEMERAL_MIN;
static mut ISN_COUNTER: u32 = 0x1020_3040;

#[inline]
unsafe fn alloc_isn() -> u32 {
    unsafe {
        let now = ptr::read_volatile(&raw const jiffies) as u32;
        ISN_COUNTER = ISN_COUNTER.wrapping_add(64_001).wrapping_add(now);
        ISN_COUNTER
    }
}

unsafe fn alloc_ephemeral_port_locked() -> u16 {
    unsafe {
        for _ in 0..=16384 {
            let candidate = NEXT_EPHEMERAL_PORT;
            NEXT_EPHEMERAL_PORT = if NEXT_EPHEMERAL_PORT >= EPHEMERAL_MAX {
                EPHEMERAL_MIN
            } else {
                NEXT_EPHEMERAL_PORT + 1
            };
            if !port_in_use_locked(candidate) {
                return candidate;
            }
        }
        EPHEMERAL_MIN
    }
}

unsafe fn port_in_use_locked(port: u16) -> bool {
    unsafe {
        let mut cur = LIST_TCP_SOCKETS;
        while !cur.is_null() {
            if (*cur).local_port == port {
                return true;
            }
            cur = (*cur).next;
        }
        false
    }
}

unsafe fn alloc_tcp_socket(with_buffers: bool) -> *mut TcpSocket {
    unsafe {
        let sock = kalloc(size_of::<TcpSocket>() as c_int) as *mut TcpSocket;
        if sock.is_null() {
            return ptr::null_mut();
        }
        memset(sock as *mut c_void, 0, size_of::<TcpSocket>());
        (*sock).conn = TcpConn::new(TcpState::Closed);

        if with_buffers {
            (*sock).rx_buf = kalloc(RX_BUF_CAP as c_int) as *mut u8;
            (*sock).tx_buf = kalloc(TX_TOTAL_CAP as c_int) as *mut u8;
            if (*sock).rx_buf.is_null() || (*sock).tx_buf.is_null() {
                if !(*sock).rx_buf.is_null() {
                    kfree((*sock).rx_buf as *mut c_void);
                }
                if !(*sock).tx_buf.is_null() {
                    kfree((*sock).tx_buf as *mut c_void);
                }
                kfree(sock as *mut c_void);
                return ptr::null_mut();
            }
        }
        sock
    }
}

unsafe fn link_tcp_socket_locked(sock: *mut TcpSocket) {
    unsafe {
        (*sock).next = LIST_TCP_SOCKETS;
        LIST_TCP_SOCKETS = sock;
    }
}

unsafe fn unlink_tcp_socket_locked(sock: *mut TcpSocket) {
    unsafe {
        let mut cur = LIST_TCP_SOCKETS;
        let mut prev: *mut TcpSocket = ptr::null_mut();
        while !cur.is_null() {
            if cur == sock {
                if prev.is_null() {
                    LIST_TCP_SOCKETS = (*cur).next;
                } else {
                    (*prev).next = (*cur).next;
                }
                (*cur).next = ptr::null_mut();
                return;
            }
            prev = cur;
            cur = (*cur).next;
        }
    }
}

unsafe fn free_tcp_socket_storage(sock: *mut TcpSocket) {
    if sock.is_null() {
        return;
    }
    unsafe {
        if !(*sock).accept_queue.is_null() {
            destroy_file((*sock).accept_queue);
            (*sock).accept_queue = ptr::null_mut();
        }
        if !(*sock).rx_buf.is_null() {
            kfree((*sock).rx_buf as *mut c_void);
            (*sock).rx_buf = ptr::null_mut();
        }
        if !(*sock).tx_buf.is_null() {
            kfree((*sock).tx_buf as *mut c_void);
            (*sock).tx_buf = ptr::null_mut();
        }
        kfree(sock as *mut c_void);
    }
}

unsafe fn find_matching_socket_locked(
    dst_port: u16,
    remote_ip: u32,
    remote_port: u16,
) -> *mut TcpSocket {
    unsafe {
        let mut cur = LIST_TCP_SOCKETS;
        while !cur.is_null() {
            if (*cur).conn.state != TcpState::Listen
                && (*cur).local_port == dst_port
                && (*cur).remote_ip == remote_ip
                && (*cur).remote_port == remote_port
            {
                return cur;
            }
            cur = (*cur).next;
        }
        ptr::null_mut()
    }
}

unsafe fn find_listen_socket_locked(dst_port: u16) -> *mut TcpSocket {
    unsafe {
        let mut cur = LIST_TCP_SOCKETS;
        while !cur.is_null() {
            if (*cur).conn.state == TcpState::Listen && (*cur).local_port == dst_port {
                return cur;
            }
            cur = (*cur).next;
        }
        ptr::null_mut()
    }
}

#[inline]
unsafe fn rx_window_u16(sock: *const TcpSocket) -> u16 {
    unsafe {
        let free = RX_BUF_CAP.saturating_sub((*sock).rx_len);
        free.min(u16::MAX as usize) as u16
    }
}

unsafe fn ring_push(sock: *mut TcpSocket, data: &[u8]) {
    if data.is_empty() {
        return;
    }
    unsafe {
        let cap = RX_BUF_CAP;
        let tail = ((*sock).rx_head + (*sock).rx_len) % cap;
        let first = data.len().min(cap - tail);
        memcpy(
            (*sock).rx_buf.add(tail) as *mut c_void,
            data.as_ptr() as *const c_void,
            first,
        );
        if data.len() > first {
            memcpy(
                (*sock).rx_buf as *mut c_void,
                data.as_ptr().add(first) as *const c_void,
                data.len() - first,
            );
        }
        (*sock).rx_len += data.len();
    }
}

unsafe fn send_tcp_segment(
    dev_hint: *mut IpDev,
    local_ip: u32,
    local_port: u16,
    remote_ip: u32,
    remote_port: u16,
    seq: u32,
    ack: u32,
    flags: u8,
    window: u16,
    mss_opt: Option<u16>,
    payload: &[u8],
    scratch: &mut [u8],
) -> c_int {
    unsafe {
        let dev = if !dev_hint.is_null() {
            dev_hint
        } else {
            get_ip_dev(remote_ip)
        };
        if dev.is_null() {
            return -1;
        }
        let src_ip = if local_ip != 0 { local_ip } else { (*dev).ip };
        let hdr = TcpHeader {
            src_port: local_port,
            dst_port: remote_port,
            seq,
            ack,
            data_offset: if mss_opt.is_some() { 6 } else { 5 },
            flags,
            window,
            checksum: 0,
            urgent_ptr: 0,
        };
        let Some(seg_len) = encode_tcp_segment(
            src_ip.to_le_bytes(),
            remote_ip.to_le_bytes(),
            &hdr,
            mss_opt,
            payload,
            scratch,
        ) else {
            return -1;
        };
        send_over_ip(dev, seg_len as c_int, scratch.as_mut_ptr(), TCP_PROTOCOL, remote_ip)
    }
}

unsafe fn wake_socket_waiters_locked(sock: *mut TcpSocket, wake_rx: bool, wake_tx: bool) {
    unsafe {
        if wake_rx && (*sock).rx_waiter_pid > 0 {
            let pid = (*sock).rx_waiter_pid;
            (*sock).rx_waiter_pid = 0;
            wake(pid);
        }
        if wake_tx && (*sock).tx_waiter_pid > 0 {
            let pid = (*sock).tx_waiter_pid;
            (*sock).tx_waiter_pid = 0;
            wake(pid);
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn init_tcp() -> c_int {
    unsafe {
        LIST_TCP_SOCKETS = ptr::null_mut();
        NEXT_EPHEMERAL_PORT = EPHEMERAL_MIN;
    }
    0
}

#[unsafe(no_mangle)]
pub extern "C" fn kill_tcp() -> c_int {
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn new_tcp(
    buf: *mut u8,
    taille: c_int,
    dev: *mut IpDev,
    ipsource: c_uint,
) -> c_int {
    if buf.is_null() || taille < 20 || dev.is_null() {
        return -1;
    }

    let seg = unsafe { core::slice::from_raw_parts(buf, taille as usize) };
    let dst_ip = unsafe { (*dev).ip };
    if !verify_tcp_checksum(ipsource.to_le_bytes(), dst_ip.to_le_bytes(), seg) {
        return -1;
    }
    let Some((hdr, payload)) = parse_tcp_segment(seg) else {
        return -1;
    };

    let mut tx_ctrl: Option<(u32, u16, u32, u16, u32, u32, u8, u16, Option<u16>)> = None;

    unsafe {
        let flags = irq_disable();
        let sock = find_matching_socket_locked(hdr.dst_port, ipsource, hdr.src_port);
        if sock.is_null() {
            let listen_sock = find_listen_socket_locked(hdr.dst_port);
            if !listen_sock.is_null() && (hdr.flags & TCP_SYN) != 0 && (hdr.flags & TCP_ACK) == 0
            {
                let child = alloc_tcp_socket(true);
                if !child.is_null() {
                    let isn = alloc_isn();
                    (*child).conn.state = TcpState::SynReceived;
                    (*child).conn.snd_una = isn;
                    (*child).conn.snd_nxt = isn.wrapping_add(1);
                    (*child).conn.snd_wnd = hdr.window;
                    (*child).conn.rcv_nxt = hdr.seq.wrapping_add(1);
                    (*child).local_ip = dst_ip;
                    (*child).local_port = hdr.dst_port;
                    (*child).remote_ip = ipsource;
                    (*child).remote_port = hdr.src_port;
                    (*child).parent_listen = listen_sock;
                    link_tcp_socket_locked(child);
                    tx_ctrl = Some((
                        dst_ip,
                        hdr.dst_port,
                        ipsource,
                        hdr.src_port,
                        isn,
                        (*child).conn.rcv_nxt,
                        TCP_SYN | TCP_ACK,
                        rx_window_u16(child),
                        Some(TCP_MSS),
                    ));
                }
            } else if (hdr.flags & TCP_RST) == 0 {
                let (rst_seq, rst_ack, rst_flags) = if (hdr.flags & TCP_ACK) != 0 {
                    (hdr.ack, 0, TCP_RST)
                } else {
                    let seg_len = (payload.len() as u32)
                        .wrapping_add(u32::from((hdr.flags & TCP_SYN) != 0))
                        .wrapping_add(u32::from((hdr.flags & TCP_FIN) != 0));
                    (0, hdr.seq.wrapping_add(seg_len), TCP_RST | TCP_ACK)
                };
                tx_ctrl = Some((
                    dst_ip,
                    hdr.dst_port,
                    ipsource,
                    hdr.src_port,
                    rst_seq,
                    rst_ack,
                    rst_flags,
                    0,
                    None,
                ));
            }
            irq_restore(flags);
        } else {
            let avail = rx_window_u16(sock);
            let res = (*sock).conn.on_segment(&hdr, payload.len(), avail);
            if res.accept_len > 0 {
                let start = res.accept_offset;
                let end = start + res.accept_len;
                ring_push(sock, &payload[start..end]);
            }

            if res.became_established && !(*sock).parent_listen.is_null() {
                let parent = (*sock).parent_listen;
                (*sock).parent_listen = ptr::null_mut();
                if !(*parent).accept_queue.is_null() {
                    file_write((*parent).accept_queue, sock as *mut c_void);
                }
            }

            let wake_rx = res.accept_len > 0 || res.peer_closed;
            let wake_tx = res.ack_advanced || res.became_established || res.peer_closed;
            wake_socket_waiters_locked(sock, wake_rx, wake_tx);

            let new_wnd = rx_window_u16(sock);
            if res.send_rst {
                let (rst_seq, rst_ack, rst_flags) = if (hdr.flags & TCP_ACK) != 0 {
                    (hdr.ack, 0, TCP_RST)
                } else {
                    (0, (*sock).conn.rcv_nxt, TCP_RST | TCP_ACK)
                };
                tx_ctrl = Some((
                    (*sock).local_ip,
                    (*sock).local_port,
                    (*sock).remote_ip,
                    (*sock).remote_port,
                    rst_seq,
                    rst_ack,
                    rst_flags,
                    0,
                    None,
                ));
            } else if res.send_syn_ack {
                tx_ctrl = Some((
                    (*sock).local_ip,
                    (*sock).local_port,
                    (*sock).remote_ip,
                    (*sock).remote_port,
                    (*sock).conn.snd_una,
                    (*sock).conn.rcv_nxt,
                    TCP_SYN | TCP_ACK,
                    new_wnd,
                    Some(TCP_MSS),
                ));
            } else if res.send_ack {
                tx_ctrl = Some((
                    (*sock).local_ip,
                    (*sock).local_port,
                    (*sock).remote_ip,
                    (*sock).remote_port,
                    (*sock).conn.snd_nxt,
                    (*sock).conn.rcv_nxt,
                    TCP_ACK,
                    new_wnd,
                    None,
                ));
            }
            irq_restore(flags);
        }

        if let Some((lip, lport, rip, rport, seq, ack, fl, wnd, mss)) = tx_ctrl {
            let mut ctrl_buf = [0u8; 64];
            send_tcp_segment(
                dev,
                lip,
                lport,
                rip,
                rport,
                seq,
                ack,
                fl,
                wnd,
                mss,
                &[],
                &mut ctrl_buf,
            );
        }
    }
    0
}

unsafe extern "C" fn read_tcp(dest: *mut c_char, nb: c_int, fich: *mut Fichier) -> c_int {
    if dest.is_null() || nb <= 0 || fich.is_null() {
        return 0;
    }
    unsafe {
        let sock = (*fich).data as *mut TcpSocket;
        if sock.is_null() {
            return -1;
        }

        let flags = irq_disable();
        while (*sock).rx_len == 0
            && !(*sock).conn.peer_eof
            && matches!(
                (*sock).conn.state,
                TcpState::Established | TcpState::CloseWait | TcpState::FinWait1 | TcpState::FinWait2
            )
        {
            (*sock).rx_waiter_pid = (*current).pid;
            go_to_sleep(500);
            (*sock).rx_waiter_pid = 0;
        }

        if (*sock).rx_len == 0 {
            let ret = if (*sock).conn.state == TcpState::Reset {
                -1
            } else {
                0
            };
            irq_restore(flags);
            return ret;
        }

        let to_copy = min(nb as usize, (*sock).rx_len);
        let mut rw_buffer = [0u8; 256];
        let mut copied = 0usize;
        while copied < to_copy {
            let step = min(256, to_copy - copied);
            let idx = ((*sock).rx_head + copied) % RX_BUF_CAP;
            let first = min(step, RX_BUF_CAP - idx);
            memcpy(
                rw_buffer.as_mut_ptr() as *mut c_void,
                (*sock).rx_buf.add(idx) as *const c_void,
                first,
            );
            if step > first {
                memcpy(
                    rw_buffer.as_mut_ptr().add(first) as *mut c_void,
                    (*sock).rx_buf as *const c_void,
                    step - first,
                );
            }
            set_cr3(mm_get_phys_cr3((*current).space));
            memcpy(
                dest.add(copied) as *mut c_void,
                rw_buffer.as_ptr() as *const c_void,
                step,
            );
            get_system_cr3();
            copied += step;
        }

        (*sock).rx_head = ((*sock).rx_head + to_copy) % RX_BUF_CAP;
        (*sock).rx_len -= to_copy;
        irq_restore(flags);
        to_copy as c_int
    }
}

unsafe extern "C" fn write_tcp(src: *const c_char, nb: c_int, fich: *mut Fichier) -> c_int {
    if src.is_null() || nb < 0 || fich.is_null() {
        return -1;
    }
    if nb == 0 {
        return 0;
    }

    unsafe {
        let sock = (*fich).data as *mut TcpSocket;
        if sock.is_null() || (*sock).tx_buf.is_null() {
            return -1;
        }

        let total = nb as usize;
        let mut sent = 0usize;
        while sent < total {
            let flags = irq_disable();
            while (*sock).conn.snd_wnd == 0
                && matches!((*sock).conn.state, TcpState::Established | TcpState::CloseWait)
            {
                (*sock).tx_waiter_pid = (*current).pid;
                go_to_sleep(200);
                (*sock).tx_waiter_pid = 0;
            }
            if !matches!((*sock).conn.state, TcpState::Established | TcpState::CloseWait) {
                irq_restore(flags);
                return if sent > 0 { sent as c_int } else { -1 };
            }

            let wnd_cap = ((*sock).conn.snd_wnd as usize).max(1);
            let chunk_len = min(total - sent, min(TX_CHUNK_MAX, wnd_cap));
            let lip = (*sock).local_ip;
            let lport = (*sock).local_port;
            let rip = (*sock).remote_ip;
            let rport = (*sock).remote_port;
            let seq = (*sock).conn.snd_nxt;
            let ack = (*sock).conn.rcv_nxt;
            let rcv_wnd = rx_window_u16(sock);
            let stage_ptr = (*sock).tx_buf.add(TX_STAGE_OFF);
            let seg_buf = core::slice::from_raw_parts_mut((*sock).tx_buf, TX_SEG_CAP);

            let mut rw_buf = [0u8; 256];
            let mut copied = 0usize;
            while copied < chunk_len {
                let step = min(256, chunk_len - copied);
                set_cr3(mm_get_phys_cr3((*current).space));
                memcpy(
                    rw_buf.as_mut_ptr() as *mut c_void,
                    src.add(sent + copied) as *const c_void,
                    step,
                );
                get_system_cr3();
                memcpy(
                    stage_ptr.add(copied) as *mut c_void,
                    rw_buf.as_ptr() as *const c_void,
                    step,
                );
                copied += step;
            }

            let target_ack = seq.wrapping_add(chunk_len as u32);
            (*sock).conn.snd_nxt = target_ack;
            irq_restore(flags);

            let stage_slice = core::slice::from_raw_parts(stage_ptr, chunk_len);
            if send_tcp_segment(
                ptr::null_mut(),
                lip,
                lport,
                rip,
                rport,
                seq,
                ack,
                TCP_PSH | TCP_ACK,
                rcv_wnd,
                None,
                stage_slice,
                seg_buf,
            ) < 0
            {
                return -1;
            }

            let mut retries = 0u32;
            loop {
                let wflags = irq_disable();
                if seq_ge((*sock).conn.snd_una, target_ack) {
                    irq_restore(wflags);
                    break;
                }
                if matches!((*sock).conn.state, TcpState::Reset | TcpState::Closed) {
                    irq_restore(wflags);
                    return -1;
                }
                (*sock).tx_waiter_pid = (*current).pid;
                go_to_sleep(300);
                (*sock).tx_waiter_pid = 0;

                if seq_ge((*sock).conn.snd_una, target_ack) {
                    irq_restore(wflags);
                    break;
                }
                retries += 1;
                if retries >= 6 {
                    irq_restore(wflags);
                    return -1;
                }
                let unacked = target_ack.wrapping_sub((*sock).conn.snd_una) as usize;
                let unacked_start = chunk_len.saturating_sub(min(unacked, chunk_len));
                let r_seq = (*sock).conn.snd_una;
                let r_ack = (*sock).conn.rcv_nxt;
                let r_wnd = rx_window_u16(sock);
                irq_restore(wflags);

                send_tcp_segment(
                    ptr::null_mut(),
                    lip,
                    lport,
                    rip,
                    rport,
                    r_seq,
                    r_ack,
                    TCP_PSH | TCP_ACK,
                    r_wnd,
                    None,
                    &stage_slice[unacked_start..chunk_len],
                    seg_buf,
                );
            }

            sent += chunk_len;
        }
        sent as c_int
    }
}

unsafe fn wire_tcp_stream_fichier(fich: *mut Fichier, sock: *mut TcpSocket) {
    unsafe {
        (*fich).read = Some(read_tcp);
        (*fich).write = Some(write_tcp);
        (*fich).close = Some(close_tcp);
        (*fich).ioctl = Some(ioctl_tcp);
        (*fich).data = sock as *mut c_void;
    }
}

unsafe extern "C" fn ioctl_tcp(call: c_int, param: *mut c_void, fich: *mut Fichier) -> c_int {
    if fich.is_null() {
        return -1;
    }
    unsafe {
        let sock = (*fich).data as *mut TcpSocket;
        if sock.is_null() {
            return -1;
        }

        match call {
            IOCTL_TCP_ACCEPT => {
                if (*sock).accept_queue.is_null() {
                    return -1;
                }
                if !param.is_null() && !is_valid_user_range(param, size_of::<TcpAddr>()) {
                    return -1;
                }

                let child = file_read((*sock).accept_queue) as *mut TcpSocket;
                if child.is_null() {
                    return -1;
                }

                let fd = get_first_libre((*current).fichier);
                if fd == -1 {
                    let f = irq_disable();
                    unlink_tcp_socket_locked(child);
                    irq_restore(f);
                    free_tcp_socket_storage(child);
                    return -6;
                }

                let child_fich = kalloc(size_of::<Fichier>() as c_int) as *mut Fichier;
                if child_fich.is_null() {
                    let f = irq_disable();
                    unlink_tcp_socket_locked(child);
                    irq_restore(f);
                    free_tcp_socket_storage(child);
                    return -1;
                }

                memset(child_fich as *mut c_void, 0, size_of::<Fichier>());
                (*child_fich).nb = fd;
                (*child_fich).owner = current;
                wire_tcp_stream_fichier(child_fich, child);
                *(*current).fichier.add(fd as usize) = child_fich;

                if !param.is_null() {
                    let peer = TcpAddr {
                        ip: (*child).remote_ip,
                        port: (*child).remote_port,
                        _pad: 0,
                    };
                    set_cr3(mm_get_phys_cr3((*current).space));
                    memcpy(
                        param,
                        (&raw const peer) as *const c_void,
                        size_of::<TcpAddr>(),
                    );
                    get_system_cr3();
                }
                fd
            }
            IOCTL_TCP_CONNECT => {
                if param.is_null() || !is_valid_user_range(param, size_of::<TcpAddr>()) {
                    return -1;
                }
                let mut target = TcpAddr {
                    ip: 0,
                    port: 0,
                    _pad: 0,
                };
                set_cr3(mm_get_phys_cr3((*current).space));
                memcpy(
                    (&raw mut target) as *mut c_void,
                    param,
                    size_of::<TcpAddr>(),
                );
                get_system_cr3();

                if target.ip == 0 || target.port == 0 {
                    return -1;
                }
                let dev = get_ip_dev(target.ip);
                if dev.is_null() {
                    return -1;
                }

                let flags = irq_disable();
                if (*sock).conn.state != TcpState::Closed {
                    irq_restore(flags);
                    return -1;
                }
                let isn = alloc_isn();
                let lport = if (*sock).local_port == 0 {
                    alloc_ephemeral_port_locked()
                } else {
                    (*sock).local_port
                };
                (*sock).local_ip = (*dev).ip;
                (*sock).local_port = lport;
                (*sock).remote_ip = target.ip;
                (*sock).remote_port = target.port;
                (*sock).conn.state = TcpState::SynSent;
                (*sock).conn.snd_una = isn;
                (*sock).conn.snd_nxt = isn.wrapping_add(1);
                (*sock).conn.snd_wnd = 0;
                (*sock).conn.rcv_nxt = 0;
                (*sock).conn.peer_eof = false;
                link_tcp_socket_locked(sock);
                let rcv_wnd = rx_window_u16(sock);
                let lip = (*sock).local_ip;
                irq_restore(flags);

                let mut syn_buf = [0u8; 64];
                for _attempt in 0..6 {
                    if send_tcp_segment(
                        dev,
                        lip,
                        lport,
                        target.ip,
                        target.port,
                        isn,
                        0,
                        TCP_SYN,
                        rcv_wnd,
                        Some(TCP_MSS),
                        &[],
                        &mut syn_buf,
                    ) < 0
                    {
                        break;
                    }

                    let wflags = irq_disable();
                    if (*sock).conn.state == TcpState::Established {
                        irq_restore(wflags);
                        return 0;
                    }
                    if matches!((*sock).conn.state, TcpState::Reset | TcpState::Closed) {
                        irq_restore(wflags);
                        return -1;
                    }
                    (*sock).tx_waiter_pid = (*current).pid;
                    go_to_sleep(400);
                    (*sock).tx_waiter_pid = 0;
                    let st = (*sock).conn.state;
                    irq_restore(wflags);

                    if st == TcpState::Established {
                        return 0;
                    }
                    if matches!(st, TcpState::Reset | TcpState::Closed) {
                        return -1;
                    }
                }

                let cflags = irq_disable();
                unlink_tcp_socket_locked(sock);
                (*sock).conn.state = TcpState::Closed;
                irq_restore(cflags);
                -1
            }
            _ => -1,
        }
    }
}

unsafe extern "C" fn close_tcp(fich: *mut Fichier) -> c_int {
    if fich.is_null() {
        return 0;
    }
    unsafe {
        let sock = (*fich).data as *mut TcpSocket;
        if sock.is_null() {
            return 0;
        }
        (*fich).data = ptr::null_mut();

        let flags = irq_disable();
        if (*sock).conn.state == TcpState::Listen {
            unlink_tcp_socket_locked(sock);
            let mut cur = LIST_TCP_SOCKETS;
            while !cur.is_null() {
                if (*cur).parent_listen == sock {
                    (*cur).parent_listen = ptr::null_mut();
                }
                cur = (*cur).next;
            }
            let aq = (*sock).accept_queue;
            (*sock).accept_queue = ptr::null_mut();
            irq_restore(flags);

            if !aq.is_null() {
                let mut child_ptr: *mut c_void = ptr::null_mut();
                while file_read_nobloc(aq, &mut child_ptr) != 0 {
                    let child = child_ptr as *mut TcpSocket;
                    if !child.is_null() {
                        let cf = irq_disable();
                        unlink_tcp_socket_locked(child);
                        irq_restore(cf);
                        free_tcp_socket_storage(child);
                    }
                }
                destroy_file(aq);
            }
            free_tcp_socket_storage(sock);
            return 0;
        }

        (*sock).closed_by_user = true;
        let mut fin_args: Option<(u32, u16, u32, u16, u32, u32, u16)> = None;
        if matches!((*sock).conn.state, TcpState::Established | TcpState::CloseWait) {
            let fin_seq = (*sock).conn.snd_nxt;
            (*sock).conn.snd_nxt = fin_seq.wrapping_add(1);
            (*sock).conn.state = if (*sock).conn.state == TcpState::Established {
                TcpState::FinWait1
            } else {
                TcpState::LastAck
            };
            fin_args = Some((
                (*sock).local_ip,
                (*sock).local_port,
                (*sock).remote_ip,
                (*sock).remote_port,
                fin_seq,
                (*sock).conn.rcv_nxt,
                rx_window_u16(sock),
            ));
        }
        irq_restore(flags);

        if let Some((lip, lport, rip, rport, fseq, fack, fwnd)) = fin_args {
            let mut ctrl_buf = [0u8; 64];
            let target_ack = fseq.wrapping_add(1);
            send_tcp_segment(
                ptr::null_mut(),
                lip,
                lport,
                rip,
                rport,
                fseq,
                fack,
                TCP_FIN | TCP_ACK,
                fwnd,
                None,
                &[],
                &mut ctrl_buf,
            );
            for _ in 0..3 {
                let wf = irq_disable();
                let done = seq_ge((*sock).conn.snd_una, target_ack)
                    || matches!((*sock).conn.state, TcpState::Closed | TcpState::Reset);
                if done {
                    irq_restore(wf);
                    break;
                }
                (*sock).tx_waiter_pid = (*current).pid;
                go_to_sleep(200);
                (*sock).tx_waiter_pid = 0;
                irq_restore(wf);
            }
        }

        let uflags = irq_disable();
        unlink_tcp_socket_locked(sock);
        irq_restore(uflags);
        free_tcp_socket_storage(sock);
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn open_sock_tcp_server(fich: *mut Fichier, port: u16) -> c_int {
    if fich.is_null() || port == 0 {
        return -1;
    }
    unsafe {
        let sock = alloc_tcp_socket(false);
        if sock.is_null() {
            return -1;
        }
        let aq = creer_file(ONE_READ, 0);
        if aq.is_null() {
            free_tcp_socket_storage(sock);
            return -1;
        }
        let flags = irq_disable();
        if !find_listen_socket_locked(port).is_null() {
            irq_restore(flags);
            destroy_file(aq);
            free_tcp_socket_storage(sock);
            printk(c"tcp: port %d already in use\n".as_ptr(), port as c_int);
            return -1;
        }
        (*sock).conn.state = TcpState::Listen;
        (*sock).local_port = port;
        (*sock).accept_queue = aq;
        link_tcp_socket_locked(sock);
        irq_restore(flags);

        (*fich).read = None;
        (*fich).write = None;
        (*fich).close = Some(close_tcp);
        (*fich).ioctl = Some(ioctl_tcp);
        (*fich).data = sock as *mut c_void;
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn open_sock_tcp_client(fich: *mut Fichier, port: u16) -> c_int {
    if fich.is_null() {
        return -1;
    }
    unsafe {
        let sock = alloc_tcp_socket(true);
        if sock.is_null() {
            return -1;
        }
        (*sock).conn.state = TcpState::Closed;
        (*sock).local_port = port;
        wire_tcp_stream_fichier(fich, sock);
    }
    0
}
