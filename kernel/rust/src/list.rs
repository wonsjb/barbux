use core::ffi::c_void;

#[repr(C)]
#[derive(Copy, Clone)]
pub struct ListHead {
    pub prev: *mut ListHead,
    pub next: *mut ListHead,
}

impl ListHead {
    pub const fn new() -> Self {
        Self {
            prev: core::ptr::null_mut(),
            next: core::ptr::null_mut(),
        }
    }
}

#[inline]
pub unsafe fn list_init(h: *mut ListHead) {
    unsafe {
        (*h).prev = core::ptr::null_mut();
        (*h).next = core::ptr::null_mut();
    }
}

#[inline]
pub unsafe fn list_empty(h: *const ListHead) -> bool {
    unsafe { (*h).next.is_null() }
}

#[inline]
pub unsafe fn list_head(h: *const ListHead) -> *mut ListHead {
    unsafe { (*h).next }
}

#[inline]
pub unsafe fn list_tail(h: *const ListHead) -> *mut ListHead {
    unsafe { (*h).prev }
}

#[inline]
pub unsafe fn list_insert_tail(h: *mut ListHead, e: *mut ListHead) {
    unsafe {
        (*e).prev = (*h).prev;
        (*e).next = core::ptr::null_mut();
        if !list_empty(h) {
            (*(*h).prev).next = e;
        } else {
            (*h).next = e;
        }
        (*h).prev = e;
    }
}

#[inline]
pub unsafe fn list_remove(h: *mut ListHead, e: *mut ListHead) {
    unsafe {
        if !(*e).next.is_null() {
            (*(*e).next).prev = (*e).prev;
        } else {
            (*h).prev = (*e).prev;
        }
        if !(*e).prev.is_null() {
            (*(*e).prev).next = (*e).next;
        } else {
            (*h).next = (*e).next;
        }
    }
}

#[inline]
pub unsafe fn list_move_tail(h: *mut ListHead, h2: *mut ListHead) {
    unsafe {
        if !list_empty(h) {
            (*(*h).next).prev = (*h2).prev;
            if !list_empty(h2) {
                (*(*h2).prev).next = (*h).next;
            } else {
                (*h2).next = (*h).next;
            }
            (*h2).prev = (*h).prev;
            list_init(h);
        }
    }
}

pub unsafe fn c_strlen(s: *const core::ffi::c_char) -> usize {
    let mut n = 0;
    if s.is_null() {
        return 0;
    }
    unsafe {
        while *s.add(n) != 0 {
            n += 1;
        }
    }
    n
}

pub unsafe fn c_strcmp(a: *const core::ffi::c_char, b: *const core::ffi::c_char) -> i32 {
    let mut i = 0;
    unsafe {
        while *a.add(i) != 0 && *b.add(i) != 0 {
            let ca = *a.add(i) as u8;
            let cb = *b.add(i) as u8;
            if ca < cb {
                return -1;
            }
            if ca > cb {
                return 1;
            }
            i += 1;
        }
        if *a.add(i) != 0 {
            return 1;
        }
        if *b.add(i) != 0 {
            return -1;
        }
    }
    0
}

pub unsafe fn c_strncmp(a: *const core::ffi::c_char, b: *const core::ffi::c_char, n: usize) -> i32 {
    let mut i = 0;
    unsafe {
        while i < n {
            let ca = *a.add(i) as u8;
            let cb = *b.add(i) as u8;
            if ca < cb {
                return -1;
            }
            if ca > cb {
                return 1;
            }
            if ca == 0 {
                return 0;
            }
            i += 1;
        }
    }
    0
}

pub unsafe fn c_strcpy(dst: *mut core::ffi::c_char, src: *const core::ffi::c_char) -> usize {
    let mut i = 0;
    unsafe {
        while *src.add(i) != 0 {
            *dst.add(i) = *src.add(i);
            i += 1;
        }
        *dst.add(i) = 0;
    }
    i
}

pub unsafe fn c_strncpy(
    dst: *mut core::ffi::c_char,
    src: *const core::ffi::c_char,
    n: usize,
) -> usize {
    let mut i = 0;
    unsafe {
        while i < n && *src.add(i) != 0 {
            *dst.add(i) = *src.add(i);
            i += 1;
        }
        *dst.add(i) = 0;
    }
    i
}

pub unsafe fn cast_void<T>(p: *mut T) -> *mut c_void {
    p as *mut c_void
}
