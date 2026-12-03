use core::ffi::{c_char, c_int, c_void};
use core::mem::size_of;
use core::ptr;

use crate::file::{close, open, read, write};
use crate::malloc::{free, malloc};
use crate::vsprintf::printf;

pub const EOF: c_int = -1;
pub const EINTR: c_int = -15;

#[repr(C)]
pub struct File {
    pub buffer: *mut c_void,
    pub taille: c_int,
    pub offset_global: c_int,
    pub offset_relatif: c_int,
    pub fichier: c_int,
}

unsafe impl Sync for File {}

const _: () = {
    assert!(size_of::<File>() == 20);
};

#[unsafe(no_mangle)]
pub unsafe extern "C" fn fopen(name: *const c_char, mode: *const c_char) -> *mut File {
    if name.is_null() || mode.is_null() {
        return ptr::null_mut();
    }
    unsafe {
        let m = match *mode as u8 {
            b'r' => 0,
            b'w' => 1,
            _ => return ptr::null_mut(),
        };
        let fd = open(name, m);
        if fd < 0 {
            return ptr::null_mut();
        }
        let fich = malloc(size_of::<File>()) as *mut File;
        if fich.is_null() {
            close(fd);
            return ptr::null_mut();
        }
        (*fich).fichier = fd;
        (*fich).buffer = ptr::null_mut();
        (*fich).taille = 0;
        (*fich).offset_global = 0;
        (*fich).offset_relatif = 0;
        fich
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn fdopen(_fildes: c_int, _mode: *const c_char) -> *mut File {
    unsafe {
        printf(c"fdopen : fonction non implementee\n".as_ptr());
    }
    ptr::null_mut()
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn freopen(
    _path: *const c_char,
    _mode: *const c_char,
    _stream: *mut File,
) -> *mut File {
    unsafe {
        printf(c"freopen : fonction non implementee\n".as_ptr());
    }
    ptr::null_mut()
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn fread(
    ptr_out: *mut c_void,
    size: usize,
    nmemb: usize,
    stream: *mut File,
) -> usize {
    if stream.is_null() || ptr_out.is_null() {
        return 0;
    }
    unsafe { read((*stream).fichier, ptr_out as *mut c_char, (size * nmemb) as c_int) as usize }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn fwrite(
    ptr_in: *const c_void,
    size: usize,
    nmemb: usize,
    stream: *mut File,
) -> usize {
    if stream.is_null() || ptr_in.is_null() {
        return 0;
    }
    unsafe { write((*stream).fichier, ptr_in as *const c_char, (size * nmemb) as c_int) as usize }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn clearerr(_stream: *mut File) {
    unsafe {
        printf(c"clearerr : fonction non implementee\n".as_ptr());
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn feof(_stream: *mut File) -> c_int {
    unsafe {
        printf(c"feof : fonction non implementee\n".as_ptr());
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn ferror(_stream: *mut File) -> c_int {
    unsafe {
        printf(c"ferror : fonction non implementee\n".as_ptr());
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn fileno(stream: *mut File) -> c_int {
    if stream.is_null() {
        return -1;
    }
    unsafe { (*stream).fichier }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn fclose(stream: *mut File) -> c_int {
    if stream.is_null() {
        return -1;
    }
    unsafe {
        if !(*stream).buffer.is_null() {
            free((*stream).buffer);
        }
        let i = close((*stream).fichier);
        free(stream as *mut c_void);
        i
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn fflush(_stream: *mut File) -> c_int {
    unsafe {
        printf(c"fflush : fonction non implementee\n".as_ptr());
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn setbuf(_stream: *mut File, _buf: *mut c_char) {
    unsafe {
        printf(c"setbuf : fonction non implementee\n".as_ptr());
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn setbuffer(_stream: *mut File, _buf: *mut c_char, _size: usize) {
    unsafe {
        printf(c"setbuffer : fonction non implementee\n".as_ptr());
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn setlinebuf(_stream: *mut File) {
    unsafe {
        printf(c"setlinebuf : fonction non implementee\n".as_ptr());
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn setvbuf(
    _stream: *mut File,
    _buf: *mut c_char,
    _mode: c_int,
    _size: usize,
) -> c_int {
    unsafe {
        printf(c"setvbuf : fonction non implementee\n".as_ptr());
    }
    0
}
