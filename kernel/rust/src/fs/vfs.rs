use core::ffi::{c_char, c_int, c_void};
use core::mem::{size_of, zeroed};
use core::ptr;

use crate::arch::x86_32::{get_system_cr3, set_cr3};
use crate::ffi::{
    BlockDev, Date, Fichier, FsDriver, Heure, VfsFichier, VfsRep, ENOFILE, ENOPERM,
};
use crate::klib::mem::{memcpy, memset};
use crate::klib::string::strlen;
use crate::list::{c_strcmp, c_strcpy, c_strncmp, c_strncpy};
use crate::mm::kalloc::{kalloc, kfree};
use crate::mm::memzone::mm_get_phys_cr3;
use crate::scheduler::current;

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

#[unsafe(no_mangle)]
pub static mut root: *mut VfsRep = ptr::null_mut();

#[unsafe(no_mangle)]
pub extern "C" fn vfs_generic_close(_fich: *mut Fichier) -> c_int {
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn vfs_generic_read(
    dest: *mut c_char,
    mut nb: c_int,
    fich: *mut Fichier,
) -> c_int {
    let mut i: c_int = 0;
    let entry_sz = size_of::<VfsFichier>() as c_int;
    unsafe {
        while nb >= entry_sz {
            let rep = getbyint((*fich).data as *mut VfsRep, (*fich).pos);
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
pub unsafe extern "C" fn vfs_generic_open(
    fich: *mut Fichier,
    mut name: *const c_char,
    _open_type: c_int,
    _vfs: *mut VfsRep,
) -> c_int {
    unsafe {
        let mut j = vfs_get_rep_null(name, root);
        if j.is_null() {
            while *name == b'/' as c_char {
                name = name.add(1);
            }
            if strlen(name) != 0 {
                return -ENOFILE;
            }
            j = root;
        }

        (*fich).data = j as *mut c_void;
        (*fich).pos = 0;
        (*fich).read = Some(vfs_generic_read);
        (*fich).close = Some(vfs_generic_close);
        (*fich).write = None;
        (*fich).ioctl = None;
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn vfs_init() -> c_int {
    unsafe {
        let r = kalloc(size_of::<VfsRep>() as c_int) as *mut VfsRep;
        if r.is_null() {
            return -1;
        }
        memset(r as *mut c_void, 0, size_of::<VfsRep>());
        (*r).name = kalloc(1) as *mut c_char;
        if (*r).name.is_null() {
            kfree(r as *mut c_void);
            return -1;
        }
        *(*r).name = 0;
        (*r).next = ptr::null_mut();
        (*r).pere = ptr::null_mut();
        (*r).fils = ptr::null_mut();
        (*r).open = Some(vfs_generic_open);
        root = r;
    }
    0
}

unsafe fn get_size(mut file: *const c_char) -> c_int {
    let mut i: c_int = 0;
    unsafe {
        while *file != b'/' as c_char {
            if *file == 0 {
                return -1;
            }
            file = file.add(1);
            i += 1;
        }
    }
    i
}

unsafe fn getbyint(racine: *mut VfsRep, mut n: c_int) -> *mut VfsRep {
    unsafe {
        let mut tmp = (*racine).fils;
        while n > 0 {
            if tmp.is_null() {
                return ptr::null_mut();
            }
            tmp = (*tmp).next;
            n -= 1;
        }
        tmp
    }
}

unsafe fn getnbyname(racine: *mut VfsRep, file: *const c_char, n: c_int) -> *mut VfsRep {
    unsafe {
        let mut tmp = (*racine).fils;
        while !tmp.is_null() {
            if c_strncmp(file, (*tmp).name, n as usize) == 0 && *(*tmp).name.add(n as usize) == 0 {
                return tmp;
            }
            tmp = (*tmp).next;
        }
    }
    ptr::null_mut()
}

unsafe fn getbyname(racine: *mut VfsRep, file: *const c_char) -> *mut VfsRep {
    unsafe {
        let mut tmp = (*racine).fils;
        while !tmp.is_null() {
            if c_strcmp(file, (*tmp).name) == 0 {
                return tmp;
            }
            tmp = (*tmp).next;
        }
    }
    ptr::null_mut()
}

unsafe fn add_to_rep(pere: *mut VfsRep, fils: *mut VfsRep) -> c_int {
    unsafe {
        (*fils).next = (*pere).fils;
        (*pere).fils = fils;
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn remove_from_rep(pere: *mut VfsRep, fils: *mut VfsRep) -> c_int {
    unsafe {
        let mut tmp2: *mut VfsRep = ptr::null_mut();
        let mut tmp = (*pere).fils;
        while tmp != fils && !tmp.is_null() {
            tmp2 = tmp;
            tmp = (*tmp).next;
        }
        if tmp.is_null() {
            return -1;
        }
        if tmp2.is_null() {
            (*pere).fils = (*tmp).next;
        } else {
            (*tmp2).next = (*tmp).next;
        }
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn vfs_get_rep(file: *const c_char, racine: *mut VfsRep) -> *mut VfsRep {
    let mut curr = file;
    unsafe {
        let tmp = (*racine).fils;
        if tmp.is_null() {
            return racine;
        }
        while *curr == b'/' as c_char {
            curr = curr.add(1);
        }
        let i = get_size(curr);
        if i == -1 {
            let tmp2 = getbyname(racine, curr);
            if tmp2.is_null() {
                return racine;
            }
            return tmp2;
        }
        let tmp2 = getnbyname(racine, curr, i);
        if tmp2.is_null() {
            return racine;
        }
        vfs_get_rep(curr.add(i as usize), tmp2)
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn vfs_get_chaine_taille(
    file: *const c_char,
    racine: *mut VfsRep,
) -> c_int {
    let mut j: c_int = 0;
    let mut curr = file;
    unsafe {
        let tmp = (*racine).fils;
        if tmp.is_null() {
            return 0;
        }
        while *curr == b'/' as c_char {
            curr = curr.add(1);
            j += 1;
        }
        let i = get_size(curr);
        if i == -1 {
            return j + strlen(curr);
        }
        let tmp2 = getnbyname(racine, curr, i);
        if tmp2.is_null() {
            return j;
        }
        i + j + vfs_get_chaine_taille(curr.add(i as usize), tmp2)
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn vfs_get_rep_null(file: *const c_char, racine: *mut VfsRep) -> *mut VfsRep {
    let mut curr = file;
    unsafe {
        while *curr == b'/' as c_char {
            curr = curr.add(1);
        }
        if *curr == 0 {
            return racine;
        }
        let tmp = (*racine).fils;
        if tmp.is_null() {
            return ptr::null_mut();
        }
        let i = get_size(curr);
        if i == -1 {
            return getbyname(racine, curr);
        }
        let tmp2 = getnbyname(racine, curr, i);
        if tmp2.is_null() {
            return ptr::null_mut();
        }
        vfs_get_rep_null(curr.add(i as usize), tmp2)
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn vfs_mount(
    dest: *const c_char,
    fs: *mut FsDriver,
    device: *mut BlockDev,
) -> c_int {
    let mut curr = dest;
    unsafe {
        let mut tmp = root;
        while *curr == b'/' as c_char {
            curr = curr.add(1);
        }

        loop {
            let i = get_size(curr);
            if i == -1 {
                break;
            }
            let mut tmp2 = getnbyname(tmp, curr, i);
            if tmp2.is_null() {
                tmp2 = kalloc(size_of::<VfsRep>() as c_int) as *mut VfsRep;
                if tmp2.is_null() {
                    return -1;
                }
                memset(tmp2 as *mut c_void, 0, size_of::<VfsRep>());
                (*tmp2).name = kalloc(i + 1) as *mut c_char;
                if (*tmp2).name.is_null() {
                    kfree(tmp2 as *mut c_void);
                    return -1;
                }
                memcpy((*tmp2).name as *mut c_void, curr as *const c_void, i as usize);
                *(*tmp2).name.add(i as usize) = 0;
                (*tmp2).pere = tmp;
                (*tmp2).fils = ptr::null_mut();
                (*tmp2).next = ptr::null_mut();
                (*tmp2).open = Some(vfs_generic_open);
                (*tmp2).umount = None;
                (*tmp2).owner = (*current).uid;
                add_to_rep(tmp, tmp2);
            }
            curr = curr.add(i as usize);
            while *curr == b'/' as c_char {
                curr = curr.add(1);
            }
            tmp = tmp2;
        }

        let mut tmp2 = getbyname(tmp, curr);
        if tmp2.is_null() {
            tmp2 = kalloc(size_of::<VfsRep>() as c_int) as *mut VfsRep;
            if tmp2.is_null() {
                return -1;
            }
            memset(tmp2 as *mut c_void, 0, size_of::<VfsRep>());
            let len = strlen(curr);
            (*tmp2).name = kalloc(len + 1) as *mut c_char;
            if (*tmp2).name.is_null() {
                kfree(tmp2 as *mut c_void);
                return -1;
            }
            c_strcpy((*tmp2).name, curr);
            (*tmp2).pere = tmp;
            (*tmp2).fils = ptr::null_mut();
            (*tmp2).next = ptr::null_mut();
            (*tmp2).owner = (*current).uid;
            let res = match (*fs).mount {
                Some(f) => f(tmp2, device, fs),
                None => -1,
            };
            if res != 0 {
                kfree((*tmp2).name as *mut c_void);
                kfree(tmp2 as *mut c_void);
                return res;
            }
            add_to_rep(tmp, tmp2);
            return 0;
        } else if (*tmp2).umount.is_none()
            && (*tmp2)
                .open
                .is_some_and(|f| (f as usize) == (vfs_generic_open as *const () as usize))
            && ((*tmp2).owner == (*current).uid || (*current).uid == 0)
        {
            (*tmp2).owner = (*current).uid;
            return match (*fs).mount {
                Some(f) => f(tmp2, device, fs),
                None => -1,
            };
        }
    }
    -1
}

unsafe fn clean_up(racine: *mut VfsRep) -> c_int {
    unsafe {
        if racine.is_null() || (*racine).pere.is_null() {
            return 0;
        }
        let tmp = (*racine).pere;
        remove_from_rep(tmp, racine);
        kfree((*racine).name as *mut c_void);
        kfree(racine as *mut c_void);
        if tmp != root && (*tmp).fils.is_null() && (*tmp).umount.is_none() {
            return clean_up(tmp);
        }
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn vfs_umount(dest: *const c_char) -> c_int {
    unsafe {
        let tmp = vfs_get_rep_null(dest, root);
        if tmp.is_null() {
            return -ENOFILE;
        }
        if (*tmp).owner != (*current).uid && (*current).uid != 0 {
            return -ENOPERM;
        }
        let umount_fn = match (*tmp).umount {
            Some(f) => f,
            None => return -1,
        };
        umount_fn(tmp);
        if !(*tmp).fils.is_null() {
            (*tmp).umount = None;
            (*tmp).open = Some(vfs_generic_open);
        } else {
            clean_up(tmp);
        }
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn vfs_open(p: *mut Fichier, name: *const c_char, open_type: c_int) -> c_int {
    unsafe {
        let tmp = vfs_get_rep(name, root);
        let i = vfs_get_chaine_taille(name, root);
        match (*tmp).open {
            Some(f) => f(p, name.add(i as usize), open_type, tmp),
            None => -1,
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn vfs_exec(
    name: *const c_char,
    console: c_int,
    block: c_int,
) -> c_int {
    unsafe {
        let tmp = vfs_get_rep(name, root);
        let i = vfs_get_chaine_taille(name, root);
        match (*tmp).exec {
            Some(f) => f(name.add(i as usize), console, block, tmp),
            None => -1,
        }
    }
}
