use core::ffi::{c_char, c_int, c_void};
use core::mem::size_of;

use crate::syscall::{sys_close, sys_ioctl, sys_mount, sys_open, sys_pipe, sys_read, sys_seek, sys_write};
use crate::vsprintf::printf;

pub const MOUNT: c_int = 0;
pub const UMOUNT: c_int = 1;

pub const ERR_NODISK: c_int = -1;
pub const ERR_NOFAT: c_int = -2;
pub const ERR_FNOF: c_int = -3;
pub const ERR_FLIMIT: c_int = -4;
pub const ERR_INVFILE: c_int = -5;

pub const FROM_BEG: c_int = 1;
pub const FROM_CUR: c_int = 2;
pub const FROM_EBD: c_int = 3;

pub const O_RDONLY: c_int = 0x1;
pub const O_WRONLY: c_int = 0x2;
pub const O_RDWR: c_int = 0x3;
pub const O_CREAT: c_int = 0x4;
pub const O_EXCL: c_int = 0x8;
pub const O_NOCTTY: c_int = 0x10;
pub const O_TRUNC: c_int = 0x20;
pub const O_APPEND: c_int = 0x40;
pub const O_NONBLOCK: c_int = 0x80;
pub const O_NDELAY: c_int = 0x80;
pub const O_SYNC: c_int = 0x100;
pub const O_NOFOLLOW: c_int = 0x200;
pub const O_DIRECTORY: c_int = 0x400;
pub const O_LARGEFILE: c_int = 0x800;

pub const ECHO: c_int = 10;
pub const NOECHO: c_int = 11;
pub const BLOCK: c_int = 12;
pub const NOBLOCK: c_int = 13;
pub const SCROLL: c_int = 14;
pub const NOSCROLL: c_int = 15;

#[repr(C)]
#[derive(Copy, Clone)]
pub struct Heure {
    pub heures: c_char,
    pub minutes: c_char,
    pub secondes: c_char,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct Date {
    pub jour: c_char,
    pub mois: c_char,
    pub annee: c_int,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct VfsFichier {
    pub nom: [c_char; 255],
    pub heuremodif: Heure,
    pub datemodif: Date,
    pub dernieraccess: Date,
    pub heurecreation: Heure,
    pub datecreation: Date,
    pub taille: c_int,
}

const _: () = {
    assert!(size_of::<VfsFichier>() == 292);
};

#[unsafe(no_mangle)]
pub unsafe extern "C" fn mount(
    fs: *const c_char,
    device: *const c_char,
    destination: *const c_char,
    options: *const c_char,
) -> c_int {
    unsafe { sys_mount(fs, device, destination, options) }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn open(file: *const c_char, open_type: c_int) -> c_int {
    unsafe { sys_open(file, open_type) }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn read(fd: c_int, data: *mut c_char, nb: c_int) -> c_int {
    unsafe { sys_read(fd, data, nb) }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn write(fd: c_int, data: *const c_char, nb: c_int) -> c_int {
    unsafe { sys_write(fd, data, nb) }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn seek(fd: c_int, depl: c_int, mode: c_int) -> c_int {
    unsafe { sys_seek(fd, depl, mode) }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn close(fd: c_int) -> c_int {
    unsafe { sys_close(fd) }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn pipe(uid: c_int) -> c_int {
    unsafe { sys_pipe(uid) }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn ioctl(fd: c_int, call: c_int, param: *mut c_void) -> c_int {
    unsafe { sys_ioctl(fd, call, param) }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn unlink(_pathname: *const c_char) -> c_int {
    unsafe {
        printf(c"unlink : fonction non implementee\n".as_ptr());
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn creat(_pathname: *const c_char, _mode: c_int) -> c_int {
    unsafe {
        printf(c"creat : fonction non implementee\n".as_ptr());
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn lseek(_fildes: c_int, _offset: c_int, _whence: c_int) -> c_int {
    unsafe {
        printf(c"lseek : fonction non implementee\n".as_ptr());
    }
    0
}
