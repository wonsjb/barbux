use core::ffi::{c_char, c_int, c_uint, c_void};
use core::mem::{size_of, zeroed};
use core::ptr;

use crate::arch::x86_32::{get_system_cr3, set_cr3};
use crate::drivers::console::printk;
use crate::ffi::{
    BlockDev, CharDev, Date, Fichier, FsDriver, Heure, VfsFichier, VfsRep, EBUSY, ENOFILE,
};
use crate::klib::mem::memcpy;
use crate::klib::string::strlen;
use crate::list::{c_strcmp, c_strncpy};
use crate::mm::kalloc::{kalloc, kfree};
use crate::mm::memzone::mm_get_phys_cr3;

const CHAR_DEV_E: c_uint = 0;
const BLOCK_DEV_E: c_uint = 1;

#[repr(C)]
#[derive(Copy, Clone)]
union DevfsDeviceUnion {
    char_device: *mut CharDev,
    block_device: *mut BlockDev,
}

#[repr(C)]
struct DevfsFile {
    name: *mut c_char,
    device: DevfsDeviceUnion,
    device_type: c_uint,
    count: c_int,
    next: *mut DevfsFile,
}

static mut DEVFS_ROOT: *mut DevfsFile = ptr::null_mut();

static HP: Heure = Heure {
    heures: 19,
    minutes: 30,
    secondes: 0,
};

static DP: Date = Date {
    jour: 19,
    mois: 2,
    annee: 1981,
};

unsafe fn get_from_name(name: *const c_char) -> *mut DevfsFile {
    unsafe {
        let mut tmp = DEVFS_ROOT;
        while !tmp.is_null() {
            if c_strcmp(name, (*tmp).name) == 0 {
                return tmp;
            }
            tmp = (*tmp).next;
        }
    }
    ptr::null_mut()
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn devfs_get_char(name: *const c_char) -> *mut CharDev {
    unsafe {
        let a_file = get_from_name(name);
        if a_file.is_null() || (*a_file).device_type != CHAR_DEV_E {
            return ptr::null_mut();
        }
        (*a_file).device.char_device
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn devfs_get_block(name: *const c_char) -> *mut BlockDev {
    unsafe {
        let a_file = get_from_name(name);
        if a_file.is_null() || (*a_file).device_type != BLOCK_DEV_E {
            return ptr::null_mut();
        }
        (*a_file).device.block_device
    }
}

unsafe fn getbyint(racine: *mut DevfsFile, mut n: c_int) -> *mut DevfsFile {
    let mut tmp = racine;
    unsafe {
        while n > 0 {
            if tmp.is_null() {
                return ptr::null_mut();
            }
            tmp = (*tmp).next;
            n -= 1;
        }
    }
    tmp
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn devfs_register_char(
    name: *const c_char,
    device: *mut CharDev,
) -> c_int {
    unsafe {
        let newdev = kalloc(size_of::<DevfsFile>() as c_int) as *mut DevfsFile;
        let len = strlen(name) as usize;
        (*newdev).name = kalloc((len + 1) as c_int) as *mut c_char;
        c_strncpy((*newdev).name, name, len + 1);
        *(*newdev).name.add(len) = 0;

        (*newdev).device.char_device = device;
        (*newdev).device_type = CHAR_DEV_E;
        (*newdev).count = 0;
        (*newdev).next = DEVFS_ROOT;
        DEVFS_ROOT = newdev;
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn devfs_register_block(
    name: *const c_char,
    device: *mut BlockDev,
) -> c_int {
    unsafe {
        printk(c"Devfs register : %s\n".as_ptr(), name);
        let newdev = kalloc(size_of::<DevfsFile>() as c_int) as *mut DevfsFile;
        let len = strlen(name) as usize;
        (*newdev).name = kalloc((len + 1) as c_int) as *mut c_char;
        c_strncpy((*newdev).name, name, len + 1);
        *(*newdev).name.add(len) = 0;

        (*newdev).device.block_device = device;
        (*newdev).device_type = BLOCK_DEV_E;
        (*newdev).count = 0;
        (*newdev).next = DEVFS_ROOT;
        DEVFS_ROOT = newdev;
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn devfs_unregister(name: *const c_char) -> c_int {
    unsafe {
        let tmp = get_from_name(name);
        if tmp.is_null() {
            return -ENOFILE;
        }
        if (*tmp).count != 0 {
            return -EBUSY;
        }

        let mut cur = DEVFS_ROOT;
        let mut prev: *mut DevfsFile = ptr::null_mut();
        while !cur.is_null() {
            if cur == tmp {
                if prev.is_null() {
                    DEVFS_ROOT = (*cur).next;
                } else {
                    (*prev).next = (*cur).next;
                }
                break;
            }
            prev = cur;
            cur = (*cur).next;
        }

        kfree((*tmp).name as *mut c_void);
        kfree(tmp as *mut c_void);
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn devfs_read(dest: *mut c_char, mut nb: c_int, fich: *mut Fichier) -> c_int {
    let mut i: c_int = 0;
    let entry_sz = size_of::<VfsFichier>() as c_int;
    unsafe {
        while nb >= entry_sz {
            let rep = getbyint(DEVFS_ROOT, (*fich).pos);
            if rep.is_null() {
                return i;
            }
            let mut send: VfsFichier = zeroed();
            c_strncpy(send.nom.as_mut_ptr(), (*rep).name, send.nom.len() - 1);
            send.nom[send.nom.len() - 1] = 0;
            send.taille = 0;
            send.heuremodif = HP;
            send.datemodif = DP;
            send.dernieraccess = DP;
            send.heurecreation = HP;
            send.datecreation = DP;

            set_cr3(mm_get_phys_cr3((*(*fich).owner).space));
            memcpy(
                dest.add(i as usize) as *mut c_void,
                (&raw const send) as *const c_void,
                size_of::<VfsFichier>(),
            );
            get_system_cr3();

            (*fich).pos += 1;
            i += entry_sz;
            nb -= entry_sz;
        }
    }
    i
}

#[unsafe(no_mangle)]
pub extern "C" fn devfs_close(_fich: *mut Fichier) -> c_int {
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn devfs_open(
    fich: *mut Fichier,
    mut name: *const c_char,
    typ: c_int,
    _vfs: *mut VfsRep,
) -> c_int {
    unsafe {
        while *name == b'/' as c_char {
            name = name.add(1);
        }

        if strlen(name) == 0 {
            (*fich).pos = 0;
            (*fich).read = Some(devfs_read);
            (*fich).close = Some(devfs_close);
            (*fich).write = None;
            (*fich).ioctl = None;
            return 0;
        }

        let tmp = get_from_name(name);
        if tmp.is_null() {
            return -ENOFILE;
        }

        match (*tmp).device_type {
            CHAR_DEV_E => {
                let cdev = (*tmp).device.char_device;
                match (*cdev).open {
                    Some(f) => f(fich, typ, cdev),
                    None => -ENOFILE,
                }
            }
            BLOCK_DEV_E => {
                let bdev = (*tmp).device.block_device;
                match (*bdev).devfs_open {
                    Some(f) => f(fich, typ, bdev),
                    None => -ENOFILE,
                }
            }
            _ => -ENOFILE,
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn devfs_unlink(name: *const c_char, _vfs: *mut VfsRep) -> c_int {
    unsafe { devfs_unregister(name) }
}

#[unsafe(no_mangle)]
pub extern "C" fn devfs_umount(_vfs: *mut VfsRep) -> c_int {
    0
}

unsafe extern "C" fn devfs_mount(
    racine: *mut VfsRep,
    _dev: *mut BlockDev,
    _driver: *mut FsDriver,
) -> c_int {
    unsafe {
        (*racine).open = Some(devfs_open);
        (*racine).unlink = Some(devfs_unlink);
        (*racine).umount = Some(devfs_umount);
    }
    0
}

unsafe extern "C" fn devfs_init(_driver: *mut FsDriver) -> c_int {
    unsafe {
        DEVFS_ROOT = ptr::null_mut();
    }
    0
}

#[used]
#[unsafe(no_mangle)]
#[unsafe(link_section = ".driver.fs")]
pub static mut devfs_fs: FsDriver = FsDriver {
    name: c"devfs".as_ptr(),
    init: Some(devfs_init),
    mount: Some(devfs_mount),
    next: ptr::null_mut(),
};
