use core::ffi::{c_char, c_int, c_uint, c_void};
use core::mem::{size_of, zeroed};
use core::ptr;

use crate::arch::x86_32::{get_system_cr3, set_cr3};
use crate::drivers::console::printk;
use crate::error::error;
use crate::ffi::{
    BlockDev, Date, Fichier, FsDriver, Heure, Process, Stat, VfsFichier, VfsRep,
    ERR_BAD_FILE_TYPE, ERR_BAD_FS, ERR_FILE_NOT_FOUND, ERR_NONE,
};
use crate::klib::ctype::{isspace, tolower};
use crate::klib::mem::memcpy;
use crate::klib::string::{strchr, strdup, utf16_to_utf8};
use crate::list::{c_strcmp, c_strncpy};
use crate::mm::kalloc::{kalloc, kfree};
use crate::mm::memzone::mm_get_phys_cr3;
use crate::process::proc0;
use crate::scheduler::current;

const FAT_DIR_ENTRY_SIZE: u32 = 32;

const FAT_ATTR_READ_ONLY: u8 = 0x01;
const FAT_ATTR_HIDDEN: u8 = 0x02;
const FAT_ATTR_SYSTEM: u8 = 0x04;
const FAT_ATTR_VOLUME_ID: u8 = 0x08;
const FAT_ATTR_DIRECTORY: u8 = 0x10;
const FAT_ATTR_ARCHIVE: u8 = 0x20;

const FAT_ATTR_LONG_NAME: u8 =
    FAT_ATTR_READ_ONLY | FAT_ATTR_HIDDEN | FAT_ATTR_SYSTEM | FAT_ATTR_VOLUME_ID;
const FAT_ATTR_VALID: u8 =
    FAT_ATTR_READ_ONLY | FAT_ATTR_HIDDEN | FAT_ATTR_SYSTEM | FAT_ATTR_DIRECTORY | FAT_ATTR_ARCHIVE;

#[repr(C, packed)]
#[derive(Copy, Clone)]
struct FatBpb {
    jmp_boot: [u8; 3],
    oem_name: [u8; 8],
    bytes_per_sector: u16,
    sectors_per_cluster: u8,
    num_reserved_sectors: u16,
    num_fats: u8,
    num_root_entries: u16,
    num_total_sectors_16: u16,
    media: u8,
    sectors_per_fat_16: u16,
    sectors_per_track: u16,
    num_heads: u16,
    num_hidden_sectors: u32,
    num_total_sectors_32: u32,
    sectors_per_fat_32: u32,
    extended_flags: u16,
    fs_version: u16,
    root_cluster: u32,
    fs_info: u16,
    backup_boot_sector: u16,
}

#[repr(C, packed)]
#[derive(Copy, Clone)]
struct FatDirEntry {
    name: [u8; 11],
    attr: u8,
    nt_reserved: u8,
    c_time_tenth: u8,
    c_time: u16,
    c_date: u16,
    a_date: u16,
    first_cluster_high: u16,
    w_time: u16,
    w_date: u16,
    first_cluster_low: u16,
    file_size: u32,
}

#[repr(C, packed)]
#[derive(Copy, Clone)]
struct FatLongNameEntry {
    id: u8,
    name1: [u16; 5],
    attr: u8,
    reserved: u8,
    checksum: u8,
    name2: [u16; 6],
    first_cluster: u16,
    name3: [u16; 2],
}

const _: () = {
    assert!(size_of::<FatBpb>() == 52);
    assert!(size_of::<FatDirEntry>() == 32);
    assert!(size_of::<FatLongNameEntry>() == 32);
};

#[repr(C)]
struct FatData {
    logical_sector_bits: c_int,
    num_sectors: u32,
    fat_sector: u16,
    sectors_per_fat: u32,
    fat_size: c_int,
    root_cluster: u32,
    root_sector: u32,
    num_root_sectors: u32,
    cluster_bits: c_int,
    cluster_eof_mark: u32,
    cluster_sector: u32,
    num_clusters: u32,
    device: *mut BlockDev,
}

#[repr(C)]
struct FatFile {
    attr: u8,
    file_size: c_int,
    file_cluster: u32,
    cur_cluster_num: u32,
    cur_cluster: u32,
    data: *mut FatData,
}

fn fat_log2(mut x: c_uint) -> c_int {
    if x == 0 {
        return -1;
    }
    let mut i = 0;
    while (x & 1) == 0 {
        x >>= 1;
        i += 1;
    }
    if x != 1 {
        return -1;
    }
    i
}

unsafe extern "C" fn fat_init(_driver: *mut FsDriver) -> c_int {
    0
}

unsafe extern "C" fn fat_mount(
    racine: *mut VfsRep,
    dev: *mut BlockDev,
    _driver: *mut FsDriver,
) -> c_int {
    let mut bpb: FatBpb = unsafe { zeroed() };
    let mut data: *mut FatData = ptr::null_mut();
    let mut err_msg: *const c_char = ptr::null();

    unsafe {
        if dev.is_null() || racine.is_null() {
            err_msg = c"no dev/root".as_ptr();
        } else {
            data = kalloc(size_of::<FatData>() as c_int) as *mut FatData;
            if data.is_null() {
                err_msg = c"out of kernel memory".as_ptr();
            } else {
                (*data).device = dev;
                let read_fn = match (*dev).read {
                    Some(f) => f,
                    None => {
                        err_msg = c"I/O error".as_ptr();
                        kfree(data as *mut c_void);
                        printk(
                            c"fat_mount(): unable to mount filesystem: %s\n".as_ptr(),
                            err_msg,
                        );
                        return -1;
                    }
                };
                let res = read_fn(
                    dev,
                    proc0,
                    (&raw mut bpb) as *mut c_void,
                    0,
                    0,
                    size_of::<FatBpb>() as c_int,
                );
                if res != size_of::<FatBpb>() as c_int {
                    err_msg = c"I/O error".as_ptr();
                } else {
                    let bytes_per_sector = u16::from_le(bpb.bytes_per_sector);
                    let sectors_per_cluster = bpb.sectors_per_cluster;
                    let num_reserved_sectors = u16::from_le(bpb.num_reserved_sectors);
                    let num_fats = bpb.num_fats;
                    let num_root_entries = u16::from_le(bpb.num_root_entries);
                    let num_total_sectors_16 = u16::from_le(bpb.num_total_sectors_16);
                    let sectors_per_fat_16 = u16::from_le(bpb.sectors_per_fat_16);
                    let num_total_sectors_32 = u32::from_le(bpb.num_total_sectors_32);
                    let sectors_per_fat_32 = u32::from_le(bpb.sectors_per_fat_32);
                    let extended_flags = u16::from_le(bpb.extended_flags);
                    let fs_version = u16::from_le(bpb.fs_version);
                    let root_cluster = u32::from_le(bpb.root_cluster);
                    let media = bpb.media;

                    'mount: {
                        (*data).logical_sector_bits = fat_log2(bytes_per_sector as c_uint);
                        if (*data).logical_sector_bits < (*dev).bloc_size_bit {
                            err_msg = c"bad logical sector size".as_ptr();
                            break 'mount;
                        }
                        (*data).logical_sector_bits -= (*dev).bloc_size_bit;

                        (*data).cluster_bits = fat_log2(sectors_per_cluster as c_uint);
                        if (*data).cluster_bits < 0 {
                            err_msg = c"bad cluster size".as_ptr();
                            break 'mount;
                        }
                        (*data).cluster_bits += (*data).logical_sector_bits;

                        (*data).fat_sector = num_reserved_sectors << (*data).logical_sector_bits;
                        if (*data).fat_sector == 0 {
                            err_msg = c"fat sector is zero".as_ptr();
                            break 'mount;
                        }

                        (*data).sectors_per_fat = (if sectors_per_fat_16 != 0 {
                            sectors_per_fat_16 as u32
                        } else {
                            sectors_per_fat_32
                        }) << (*data).logical_sector_bits;
                        if (*data).sectors_per_fat == 0 {
                            err_msg = c"no sectors per fat".as_ptr();
                            break 'mount;
                        }

                        (*data).num_sectors = (if num_total_sectors_16 != 0 {
                            num_total_sectors_16 as u32
                        } else {
                            num_total_sectors_32
                        }) << (*data).logical_sector_bits;
                        if (*data).num_sectors == 0 {
                            err_msg = c"zero sector count".as_ptr();
                            break 'mount;
                        }

                        if num_fats == 0 {
                            err_msg = c"root directory has 0 fats".as_ptr();
                            break 'mount;
                        }

                        (*data).root_sector =
                            ((*data).fat_sector as u32) + (num_fats as u32) * (*data).sectors_per_fat;
                        (*data).num_root_sectors = (((num_root_entries as u32)
                            * FAT_DIR_ENTRY_SIZE
                            + (bytes_per_sector as u32)
                            - 1)
                            >> ((*data).logical_sector_bits + (*dev).bloc_size_bit))
                            << (*data).logical_sector_bits;

                        (*data).cluster_sector = (*data).root_sector + (*data).num_root_sectors;
                        (*data).num_clusters = (((*data).num_sectors - (*data).cluster_sector)
                            >> ((*data).cluster_bits + (*data).logical_sector_bits))
                            + 2;
                        if (*data).num_clusters <= 2 {
                            err_msg = c"cluster count less than 2".as_ptr();
                            break 'mount;
                        }

                        if sectors_per_fat_16 == 0 {
                            (*data).root_cluster = root_cluster;
                            (*data).fat_size = 32;
                            (*data).cluster_eof_mark = 0x0fff_fff8;

                            if (extended_flags & 0x80) != 0 {
                                let active_fat = (extended_flags & 0xf) as u32;
                                if active_fat >= (num_fats as u32) {
                                    break 'mount;
                                }
                                (*data).fat_sector = ((*data).fat_sector as u32
                                    + active_fat * (*data).sectors_per_fat)
                                    as u16;
                            }

                            if num_root_entries != 0 || fs_version != 0 {
                                break 'mount;
                            }
                        } else {
                            (*data).root_cluster = u32::MAX;
                            if (*data).num_clusters <= 4085 + 2 {
                                (*data).fat_size = 12;
                                (*data).cluster_eof_mark = 0x0ff8;
                            } else {
                                (*data).fat_size = 16;
                                (*data).cluster_eof_mark = 0xfff8;
                            }
                        }

                        if (*data).num_sectors <= ((*data).fat_sector as u32) {
                            break 'mount;
                        }

                        let mut first_fat: u32 = 0;
                        if read_fn(
                            dev,
                            proc0,
                            (&raw mut first_fat) as *mut c_void,
                            (*data).fat_sector as c_int,
                            0,
                            size_of::<u32>() as c_int,
                        ) != size_of::<u32>() as c_int
                        {
                            err_msg = c"I/O error".as_ptr();
                            break 'mount;
                        }

                        first_fat = u32::from_le(first_fat);
                        let magic: u32 = if (*data).fat_size == 32 {
                            first_fat &= 0x0fff_ffff;
                            0x0fff_ff00
                        } else if (*data).fat_size == 16 {
                            first_fat &= 0x0000_ffff;
                            0xff00
                        } else {
                            first_fat &= 0x0000_0fff;
                            0x0f00
                        };

                        if (first_fat | 0x8) != (magic | (media as u32) | 0x8) {
                            break 'mount;
                        }

                        (*racine).data = data as *mut c_void;
                        (*racine).open = Some(fat_open);
                        (*racine).label = Some(fat_label);
                        return 0;
                    }
                }
            }
        }

        if !data.is_null() {
            kfree(data as *mut c_void);
        }
        if !err_msg.is_null() {
            printk(
                c"fat_mount(): unable to mount filesystem: %s\n".as_ptr(),
                err_msg,
            );
        } else {
            printk(c"fat_mount(): unable to mount filesystem\n".as_ptr());
        }
    }
    -1
}

unsafe fn fat_read_data(
    fich: *mut FatFile,
    offset: c_int,
    mut len: usize,
    p: *mut Process,
    mut buf: *mut c_char,
) -> c_int {
    let mut ret: c_int = 0;
    unsafe {
        let data = (*fich).data;
        let dev = (*data).device;
        let read_fn = match (*dev).read {
            Some(f) => f,
            None => return -1,
        };

        if (*fich).file_cluster == u32::MAX {
            let root_bytes = (*data).num_root_sectors << (*dev).bloc_size_bit;
            if (offset as u32) >= root_bytes {
                return 0;
            }
            let mut size = (root_bytes - (offset as u32)) as usize;
            if size > len {
                size = len;
            }
            if read_fn(
                dev,
                p,
                buf as *mut c_void,
                (*data).root_sector as c_int,
                offset,
                size as c_int,
            ) != size as c_int
            {
                return -1;
            }
            return size as c_int;
        }

        let logical_cluster_bits =
            (*data).cluster_bits + (*data).logical_sector_bits + (*dev).bloc_size_bit;
        let mut logical_cluster = (offset as u32) >> logical_cluster_bits;
        let mut cur_offset = (offset as u32) & ((1u32 << logical_cluster_bits) - 1);

        if logical_cluster < (*fich).cur_cluster_num {
            (*fich).cur_cluster_num = 0;
            (*fich).cur_cluster = (*fich).file_cluster;
        }

        while len > 0 {
            while logical_cluster > (*fich).cur_cluster_num {
                let mut next_cluster: u32 = 0;
                let fat_offset: u32 = match (*data).fat_size {
                    32 => (*fich).cur_cluster << 2,
                    16 => (*fich).cur_cluster << 1,
                    _ => (*fich).cur_cluster + ((*fich).cur_cluster >> 1),
                };

                let entry_bytes = (((*data).fat_size + 7) >> 3) as c_int;
                let res = read_fn(
                    dev,
                    proc0,
                    (&raw mut next_cluster) as *mut c_void,
                    (*data).fat_sector as c_int,
                    fat_offset as c_int,
                    entry_bytes,
                );
                if res != entry_bytes {
                    return -1;
                }

                next_cluster = u32::from_le(next_cluster);
                match (*data).fat_size {
                    32 => next_cluster &= 0x0FFF_FFFF,
                    16 => next_cluster &= 0xFFFF,
                    12 => {
                        if ((*fich).cur_cluster & 1) != 0 {
                            next_cluster >>= 4;
                        }
                        next_cluster &= 0x0FFF;
                    }
                    _ => {}
                }

                if next_cluster >= (*data).cluster_eof_mark {
                    return ret;
                }

                if next_cluster < 2 || next_cluster >= (*data).num_clusters {
                    error(ERR_BAD_FS, c"invalid cluster".as_ptr());
                    return -1;
                }

                (*fich).cur_cluster = next_cluster;
                (*fich).cur_cluster_num += 1;
            }

            let sector = (*data).cluster_sector
                + (((*fich).cur_cluster - 2)
                    << ((*data).cluster_bits + (*data).logical_sector_bits));
            let mut size = ((1usize << logical_cluster_bits) - (cur_offset as usize)) as usize;
            if size > len {
                size = len;
            }

            let res = read_fn(
                dev,
                p,
                buf as *mut c_void,
                sector as c_int,
                cur_offset as c_int,
                size as c_int,
            );
            if res < 0 {
                return res;
            }

            len -= size;
            buf = buf.add(size);
            ret += size as c_int;
            logical_cluster += 1;
            cur_offset = 0;
        }
    }
    ret
}

fn fat_decode_time(t: u16) -> Heure {
    Heure {
        heures: ((t >> 11) & 0x1f) as c_char,
        minutes: ((t >> 5) & 0x3f) as c_char,
        secondes: ((t & 0x1f) * 2) as c_char,
    }
}

fn fat_decode_date(d: u16) -> Date {
    if d == 0 {
        return Date {
            jour: 19,
            mois: 2,
            annee: 1981,
        };
    }
    Date {
        jour: (d & 0x1f) as c_char,
        mois: ((d >> 5) & 0x0f) as c_char,
        annee: 1980 + ((d >> 9) & 0x7f) as c_int,
    }
}

enum FatEntryStep {
    Skip,
    Ready { has_lfn: bool },
}

unsafe fn fat_process_dir_entry(
    dir: &mut FatDirEntry,
    lfn_buf: *mut c_char,
    short_buf: &mut [c_char; 16],
    unibuf: *mut u16,
    slot: &mut c_int,
    slots: &mut c_int,
    checksum: &mut c_int,
) -> FatEntryStep {
    unsafe {
        if dir.attr == FAT_ATTR_LONG_NAME {
            let long_name = (dir as *const FatDirEntry) as *const FatLongNameEntry;
            let mut id = (*long_name).id;
            let ln_checksum = (*long_name).checksum;

            if (id & 0x40) != 0 {
                id &= 0x3f;
                *slots = id as c_int;
                *slot = id as c_int;
                *checksum = ln_checksum as c_int;
            }

            if (id as c_int) != *slot
                || *slot == 0
                || *slots > 0x40
                || *checksum != (ln_checksum as c_int)
            {
                *checksum = -1;
                return FatEntryStep::Skip;
            }

            *slot -= 1;
            let base = (*slot as usize) * 13;
            memcpy(
                unibuf.add(base) as *mut c_void,
                (&raw const (*long_name).name1) as *const c_void,
                5 * 2,
            );
            memcpy(
                unibuf.add(base + 5) as *mut c_void,
                (&raw const (*long_name).name2) as *const c_void,
                6 * 2,
            );
            memcpy(
                unibuf.add(base + 11) as *mut c_void,
                (&raw const (*long_name).name3) as *const c_void,
                2 * 2,
            );
            return FatEntryStep::Skip;
        }

        if dir.name[0] == 0xe5 || (dir.attr & !FAT_ATTR_VALID) != 0 {
            *checksum = -1;
            *slot = -1;
            return FatEntryStep::Skip;
        }

        if dir.name[0] == 0x05 {
            dir.name[0] = 0xe5;
        }

        let mut has_lfn = false;
        if *checksum != -1 && *slot == 0 {
            let mut sum: u8 = 0;
            for &b in dir.name.iter() {
                sum = sum.rotate_right(1).wrapping_add(b);
            }
            if (sum as c_int) == *checksum {
                let count = (*slots as usize) * 13;
                for u in 0..count {
                    *unibuf.add(u) = u16::from_le(*unibuf.add(u));
                }
                let end = utf16_to_utf8(lfn_buf as *mut u8, unibuf, count);
                *end = 0;
                has_lfn = *lfn_buf != 0;
            }
            *checksum = -1;
        }

        let mut idx = 0usize;
        for i in 0..8 {
            let ch = dir.name[i];
            if ch == 0 || isspace(ch as c_int) != 0 {
                break;
            }
            short_buf[idx] = tolower(ch as c_int) as c_char;
            idx += 1;
        }
        short_buf[idx] = b'.' as c_char;
        for i in 8..11 {
            let ch = dir.name[i];
            if ch == 0 || isspace(ch as c_int) != 0 {
                break;
            }
            idx += 1;
            short_buf[idx] = tolower(ch as c_int) as c_char;
        }
        if short_buf[idx] != (b'.' as c_char) {
            idx += 1;
        }
        short_buf[idx] = 0;

        FatEntryStep::Ready { has_lfn }
    }
}

unsafe fn fat_find_dir(data: *mut FatFile, mut path: *const c_char) -> *mut c_char {
    let mut dir: FatDirEntry = unsafe { zeroed() };
    let mut short_buf: [c_char; 16] = [0; 16];
    let mut slot: c_int = -1;
    let mut slots: c_int = -1;
    let mut checksum: c_int = -1;
    let mut offset: c_int = -(size_of::<FatDirEntry>() as c_int);

    unsafe {
        if ((*data).attr & FAT_ATTR_DIRECTORY) == 0 {
            error(ERR_BAD_FILE_TYPE, c"not a directory".as_ptr());
            return ptr::null_mut();
        }

        while *path == b'/' as c_char {
            path = path.add(1);
        }

        let dirp = strchr(path, b'/' as c_int);
        let dirname = if !dirp.is_null() {
            let len = (dirp as usize) - (path as usize);
            let d = kalloc((len + 1) as c_int) as *mut c_char;
            if d.is_null() {
                return ptr::null_mut();
            }
            memcpy(d as *mut c_void, path as *const c_void, len);
            *d.add(len) = 0;
            d
        } else {
            let d = strdup(path);
            if d.is_null() {
                return ptr::null_mut();
            }
            d
        };

        let filename = kalloc(0x40 * 13 * 4 + 1) as *mut c_char;
        let unibuf = kalloc(0x40 * 13 * 2) as *mut u16;
        if filename.is_null() || unibuf.is_null() {
            kfree(filename as *mut c_void);
            kfree(unibuf as *mut c_void);
            kfree(dirname as *mut c_void);
            return ptr::null_mut();
        }

        loop {
            offset += size_of::<FatDirEntry>() as c_int;
            let res = fat_read_data(
                data,
                offset,
                size_of::<FatDirEntry>(),
                proc0,
                (&raw mut dir) as *mut c_char,
            );
            if res != (size_of::<FatDirEntry>() as c_int) || dir.name[0] == 0 {
                if (*current)._errno == ERR_NONE {
                    error(ERR_FILE_NOT_FOUND, c"file not found".as_ptr());
                }
                break;
            }

            if let FatEntryStep::Ready { has_lfn } = fat_process_dir_entry(
                &mut dir,
                filename,
                &mut short_buf,
                unibuf,
                &mut slot,
                &mut slots,
                &mut checksum,
            ) {
                if has_lfn && c_strcmp(dirname, filename) == 0 {
                    break;
                }
                if c_strcmp(dirname, short_buf.as_ptr()) == 0 {
                    break;
                }
            }
        }

        kfree(unibuf as *mut c_void);
        kfree(filename as *mut c_void);
        kfree(dirname as *mut c_void);

        (*data).attr = dir.attr;
        (*data).file_size = u32::from_le(ptr::read_unaligned(&raw const dir.file_size)) as c_int;
        let hi = u16::from_le(ptr::read_unaligned(&raw const dir.first_cluster_high)) as u32;
        let lo = u16::from_le(ptr::read_unaligned(&raw const dir.first_cluster_low)) as u32;
        (*data).file_cluster = (hi << 16) | lo;
        (*data).cur_cluster_num = u32::MAX;

        dirp
    }
}

unsafe extern "C" fn fat_dir_read(dest: *mut c_char, mut nb: c_int, fich: *mut Fichier) -> c_int {
    let entry_sz = size_of::<VfsFichier>() as c_int;
    let mut written: c_int = 0;
    let mut short_buf: [c_char; 16] = [0; 16];

    unsafe {
        let a_file = (*fich).data as *mut FatFile;
        let filename = kalloc(0x40 * 13 * 4 + 1) as *mut c_char;
        let unibuf = kalloc(0x40 * 13 * 2) as *mut u16;
        if filename.is_null() || unibuf.is_null() {
            kfree(filename as *mut c_void);
            kfree(unibuf as *mut c_void);
            return 0;
        }

        'outer: while nb >= entry_sz {
            let mut slot: c_int = -1;
            let mut slots: c_int = -1;
            let mut checksum: c_int = -1;

            loop {
                let mut dir: FatDirEntry = zeroed();
                let res = fat_read_data(
                    a_file,
                    (*fich).pos,
                    size_of::<FatDirEntry>(),
                    proc0,
                    (&raw mut dir) as *mut c_char,
                );
                if res != (size_of::<FatDirEntry>() as c_int) || dir.name[0] == 0 {
                    break 'outer;
                }
                (*fich).pos += size_of::<FatDirEntry>() as c_int;

                if let FatEntryStep::Ready { has_lfn } = fat_process_dir_entry(
                    &mut dir,
                    filename,
                    &mut short_buf,
                    unibuf,
                    &mut slot,
                    &mut slots,
                    &mut checksum,
                ) {
                    let display_name = if has_lfn {
                        filename as *const c_char
                    } else {
                        short_buf.as_ptr()
                    };
                    if c_strcmp(display_name, c".".as_ptr()) == 0
                        || c_strcmp(display_name, c"..".as_ptr()) == 0
                    {
                        slot = -1;
                        slots = -1;
                        checksum = -1;
                        continue;
                    }

                    let mut send: VfsFichier = zeroed();
                    c_strncpy(send.nom.as_mut_ptr(), display_name, send.nom.len() - 1);
                    send.nom[send.nom.len() - 1] = 0;
                    send.taille = if (dir.attr & FAT_ATTR_DIRECTORY) != 0 {
                        0
                    } else {
                        u32::from_le(ptr::read_unaligned(&raw const dir.file_size)) as c_int
                    };
                    let w_time = u16::from_le(ptr::read_unaligned(&raw const dir.w_time));
                    let w_date = u16::from_le(ptr::read_unaligned(&raw const dir.w_date));
                    let a_date = u16::from_le(ptr::read_unaligned(&raw const dir.a_date));
                    let c_time = u16::from_le(ptr::read_unaligned(&raw const dir.c_time));
                    let c_date = u16::from_le(ptr::read_unaligned(&raw const dir.c_date));
                    send.heuremodif = fat_decode_time(w_time);
                    send.datemodif = fat_decode_date(w_date);
                    send.dernieraccess = fat_decode_date(a_date);
                    send.heurecreation = fat_decode_time(c_time);
                    send.datecreation = fat_decode_date(c_date);

                    set_cr3(mm_get_phys_cr3((*(*fich).owner).space));
                    memcpy(
                        dest.add(written as usize) as *mut c_void,
                        (&raw const send) as *const c_void,
                        size_of::<VfsFichier>(),
                    );
                    get_system_cr3();

                    written += entry_sz;
                    nb -= entry_sz;
                    break;
                }
            }
        }

        kfree(unibuf as *mut c_void);
        kfree(filename as *mut c_void);
    }
    written
}

unsafe extern "C" fn fat_fstat(buf: *mut Stat, fich: *mut Fichier) -> c_int {
    unsafe {
        let mut a_stat: Stat = zeroed();
        a_stat.st_size = (*fich).size;

        set_cr3(mm_get_phys_cr3((*(*fich).owner).space));
        memcpy(
            buf as *mut c_void,
            (&raw const a_stat) as *const c_void,
            size_of::<Stat>(),
        );
        get_system_cr3();
    }
    0
}

unsafe extern "C" fn fat_open(
    fich: *mut Fichier,
    name: *const c_char,
    _open_type: c_int,
    vfs: *mut VfsRep,
) -> c_int {
    unsafe {
        let a_file = kalloc(size_of::<FatFile>() as c_int) as *mut FatFile;
        if !a_file.is_null() {
            let data = (*vfs).data as *mut FatData;
            if !data.is_null() {
                (*a_file).data = data;
                (*a_file).file_cluster = (*data).root_cluster;
                (*a_file).cur_cluster_num = u32::MAX;
                (*a_file).attr = FAT_ATTR_DIRECTORY;

                let mut p = name;
                while !p.is_null() {
                    while *p == b'/' as c_char {
                        p = p.add(1);
                    }
                    if *p == 0 {
                        break;
                    }
                    (*current)._errno = ERR_NONE;
                    p = fat_find_dir(a_file, p);
                    if (*current)._errno != ERR_NONE {
                        kfree(a_file as *mut c_void);
                        let err = (*current)._errno;
                        return if err != ERR_NONE { -err } else { -1 };
                    }
                }

                (*fich).data = a_file as *mut c_void;
                (*fich).write = None;
                (*fich).ioctl = None;
                (*fich).close = Some(fat_close);
                (*fich).fstat = Some(fat_fstat);
                (*fich).pos = 0;
                if ((*a_file).attr & FAT_ATTR_DIRECTORY) != 0 {
                    (*fich).read = Some(fat_dir_read);
                    (*fich).size = 0;
                } else {
                    (*fich).read = Some(fat_read);
                    (*fich).size = (*a_file).file_size;
                }
                return ERR_NONE;
            }
            kfree(a_file as *mut c_void);
        }

        let err = (*current)._errno;
        if err != ERR_NONE {
            -err
        } else {
            -1
        }
    }
}

unsafe extern "C" fn fat_read(dest: *mut c_char, mut nb: c_int, fich: *mut Fichier) -> c_int {
    unsafe {
        if (*fich).pos >= (*fich).size {
            return 0;
        }
        if nb > (*fich).size - (*fich).pos {
            nb = (*fich).size - (*fich).pos;
        }
        let res = fat_read_data(
            (*fich).data as *mut FatFile,
            (*fich).pos,
            nb as usize,
            (*fich).owner,
            dest,
        );
        if res > 0 {
            (*fich).pos += res;
        }
        res
    }
}

unsafe extern "C" fn fat_close(fich: *mut Fichier) -> c_int {
    unsafe {
        kfree((*fich).data);
    }
    0
}

unsafe extern "C" fn fat_label(label: *mut c_char, vfs: *mut VfsRep) -> c_int {
    unsafe {
        let data = (*vfs).data as *mut FatData;
        let mut offset: c_int = -(size_of::<FatDirEntry>() as c_int);

        let mut a_file: FatFile = zeroed();
        a_file.file_cluster = (*data).root_cluster;
        a_file.cur_cluster_num = u32::MAX;
        a_file.attr = FAT_ATTR_DIRECTORY;
        a_file.data = data;

        loop {
            let mut dir: FatDirEntry = zeroed();
            offset += size_of::<FatDirEntry>() as c_int;
            let res = fat_read_data(
                &raw mut a_file,
                offset,
                size_of::<FatDirEntry>(),
                proc0,
                (&raw mut dir) as *mut c_char,
            );
            if res != (size_of::<FatDirEntry>() as c_int) || dir.name[0] == 0 {
                if (*current)._errno != ERR_NONE {
                    return (*current)._errno;
                }
                *label = 0;
                return ERR_NONE;
            }

            if dir.attr == FAT_ATTR_VOLUME_ID {
                c_strncpy(label, dir.name.as_ptr() as *const c_char, 11);
                return ERR_NONE;
            }
        }
    }
}

#[used]
#[unsafe(no_mangle)]
#[unsafe(link_section = ".driver.fs")]
pub static mut fat_fs: FsDriver = FsDriver {
    name: c"vfat".as_ptr(),
    init: Some(fat_init),
    mount: Some(fat_mount),
    next: ptr::null_mut(),
};
