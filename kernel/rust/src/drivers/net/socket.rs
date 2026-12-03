use core::ffi::{c_int, c_void};
use core::mem::size_of;
use core::ptr;

use crate::drivers::net::tcp::{open_sock_tcp_client, open_sock_tcp_server};
use crate::drivers::net::udp::open_sock_udp;
use crate::ffi::{Fichier, SOCK_TCP_CLIENT, SOCK_TCP_SERVEUR, SOCK_UDP};
use crate::fs::fichier::get_first_libre;
use crate::klib::mem::memset;
use crate::mm::kalloc::{kalloc, kfree};
use crate::scheduler::current;

#[unsafe(no_mangle)]
pub unsafe extern "C" fn socket_create(typ: c_int, port: u16) -> c_int {
    unsafe {
        let i = get_first_libre((*current).fichier);
        if i == -1 {
            return -6;
        }

        let fich = kalloc(size_of::<Fichier>() as c_int) as *mut Fichier;
        *(*current).fichier.add(i as usize) = fich;
        if fich.is_null() {
            return -1;
        }

        memset(fich as *mut c_void, 0, size_of::<Fichier>());
        (*fich).nb = i;
        (*fich).owner = current;

        match typ {
            SOCK_UDP => {
                open_sock_udp(fich, port);
                i
            }
            SOCK_TCP_CLIENT => {
                if open_sock_tcp_client(fich, port) < 0 {
                    kfree(fich as *mut c_void);
                    *(*current).fichier.add(i as usize) = ptr::null_mut();
                    return -1;
                }
                i
            }
            SOCK_TCP_SERVEUR => {
                if open_sock_tcp_server(fich, port) < 0 {
                    kfree(fich as *mut c_void);
                    *(*current).fichier.add(i as usize) = ptr::null_mut();
                    return -1;
                }
                i
            }
            _ => {
                kfree(fich as *mut c_void);
                *(*current).fichier.add(i as usize) = ptr::null_mut();
                -1
            }
        }
    }
}
