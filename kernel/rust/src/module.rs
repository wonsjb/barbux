use core::ffi::{c_char, c_int};
use core::mem::size_of;
use core::ptr;

use crate::drivers::console::printk;
use crate::ffi::{
    Bmodule, BmoduleHandler, BmoduleHeader, MultibootInfo, MultibootModule, BMODULE_MAGIC,
};
use crate::list::{list_empty, list_head, list_init, list_insert_tail, list_move_tail, list_remove, ListHead};
use crate::mm::kalloc::kalloc;
use crate::panic::panic;
use crate::syms::symtable_bmh;

static mut BMODULE_HANDLERS: ListHead = ListHead::new();
static mut BMODULES_INACTIVE: ListHead = ListHead::new();

#[unsafe(no_mangle)]
pub unsafe extern "C" fn bmodule_handler_register(bmh: *mut BmoduleHandler) {
    unsafe {
        if let Some(init_fn) = (*bmh).init {
            init_fn();
        }
        list_init(&raw mut (*bmh).modules);
        list_insert_tail(&raw mut BMODULE_HANDLERS, &raw mut (*bmh).link);
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn bmodule_handler_destroy(bmh: *mut BmoduleHandler) {
    unsafe {
        if !list_empty(&raw const (*bmh).modules) && (*bmh).detach.is_none() {
            panic(
                c"Requesting destruction of a module owning handler without a detach() function"
                    .as_ptr(),
            );
        }

        let mut e = list_head(&raw const (*bmh).modules);
        while !e.is_null() {
            let next = (*e).next;
            if let Some(detach_fn) = (*bmh).detach {
                if detach_fn(e as *mut Bmodule) != 0 {
                    panic(c"Module detach() failure while destroying handler".as_ptr());
                }
            }
            e = next;
        }

        list_move_tail(&raw mut (*bmh).modules, &raw mut BMODULES_INACTIVE);
        list_remove(&raw mut BMODULE_HANDLERS, &raw mut (*bmh).link);
        if let Some(destroy_fn) = (*bmh).destroy {
            destroy_fn();
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn bmodules_init() {
    unsafe {
        list_init(&raw mut BMODULES_INACTIVE);
        list_init(&raw mut BMODULE_HANDLERS);
        bmodule_handler_register(&raw mut symtable_bmh);
    }
}

unsafe fn bmodule_probe(bm: *mut Bmodule) -> *mut BmoduleHandler {
    unsafe {
        let mut e = BMODULE_HANDLERS.next;
        while !e.is_null() {
            let bmh = e as *mut BmoduleHandler;
            if let Some(match_fn) = (*bmh).match_fn {
                if match_fn((*bm).header) != 0 {
                    return bmh;
                }
            }
            e = (*e).next;
        }
        ptr::null_mut()
    }
}

unsafe fn bmodule_attach(bm: *mut Bmodule, bmh: *mut BmoduleHandler) -> c_int {
    unsafe {
        (*bm).handler = bmh;
        list_insert_tail(&raw mut (*bmh).modules, &raw mut (*bm).link);
        if let Some(attach_fn) = (*bmh).attach {
            if attach_fn(bm) == 0 {
                return 0;
            }
        }
        (*bm).handler = ptr::null_mut();
        list_remove(&raw mut (*bmh).modules, &raw mut (*bm).link);
        1
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn bmodule_load(pa: u32, sz: usize) -> c_int {
    if sz < size_of::<BmoduleHeader>() {
        return -1;
    }

    unsafe {
        let bh = pa as *mut BmoduleHeader;
        if (*bh).magic != BMODULE_MAGIC {
            return -1;
        }

        let mut cksum: u32 = (*bh).magic;
        cksum = cksum.wrapping_add((*bh).model);
        cksum = cksum.wrapping_add((*bh).size);
        cksum = cksum.wrapping_add((*bh).cksum);
        if cksum != 0 {
            return -1;
        }

        let bm = kalloc(size_of::<Bmodule>() as c_int) as *mut Bmodule;
        if bm.is_null() {
            return -1;
        }

        list_init(&raw mut (*bm).link);
        (*bm).header = bh;
        (*bm).handler = ptr::null_mut();
        (*bm).addr = pa.wrapping_add(size_of::<BmoduleHeader>() as u32);

        let bmh = bmodule_probe(bm);
        if !bmh.is_null() {
            if bmodule_attach(bm, bmh) == 0 {
                return 0;
            }
            printk(
                c"bmodule_load(): module attach failed (model %x, size %d)\n".as_ptr(),
                (*bh).model,
                (*bh).size,
            );
        } else {
            printk(
                c"bmodule_load(): unhandled module (model %x, size %d)\n".as_ptr(),
                (*bh).model,
                (*bh).size,
            );
        }

        list_insert_tail(&raw mut BMODULES_INACTIVE, &raw mut (*bm).link);
        0
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn mb_load_modules(mbi_ptr: *mut MultibootInfo) -> c_int {
    unsafe {
        if mbi_ptr.is_null() || ((*mbi_ptr).flags & 0x8) == 0 || (*mbi_ptr).mods_count == 0 {
            return 0;
        }

        let mods = (*mbi_ptr).mods_addr as *const MultibootModule;
        let count = (*mbi_ptr).mods_count as usize;
        let mut i = 0;
        while i < count {
            let m = &*mods.add(i);
            let ret = bmodule_load(m.mod_start, m.mod_end.wrapping_sub(m.mod_start) as usize);
            if ret != 0 {
                printk(
                    c"Failed to load module %s!\n".as_ptr(),
                    m.string as *const c_char,
                );
            }
            i += 1;
        }
        0
    }
}
