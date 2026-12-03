use core::cmp::min;
use core::ffi::{c_char, c_int, c_uint, c_void};
use core::mem::{size_of, zeroed};
use core::ptr;

use crate::arch::x86_32::{get_system_cr3, inb, inw, outb, outw, set_cr3};
use crate::drivers::block::compute_block_offset;
use crate::drivers::console::printk;
use crate::drivers::devfs::devfs_register_block;
use crate::ffi::{
    c_ulong, BlockDev, BlockDriver, DskPart, Fichier, IdeController, IdeDevice, IdeDeviceInfo,
    Process, Secteur0, EBUSY, EINVAL, EIO, ENOENT, ENXIO, O_RDONLY, O_WRONLY, UNLOCKED,
};
use crate::klib::mem::memset;
use crate::klib::mutex::{mutex_init, mutex_lock, mutex_unlock};
use crate::klib::vsprintf::{snprintf, sprintf};
use crate::mm::kalloc::{kalloc, kfree};
use crate::mm::memzone::mm_get_phys_cr3;
use crate::process::udelay;

const ATA_ERROR: u16 = 0x01;
const ATA_PRECOMP: u16 = 0x01;
const ATA_SECTOR_COUNT: u16 = 0x02;
const ATA_SECTOR_NUMBER: u16 = 0x03;
const ATA_CYL_LSB: u16 = 0x04;
const ATA_CYL_MSB: u16 = 0x05;
const ATA_DRIVE: u16 = 0x06;
const ATA_D_IBM: u8 = 0xa0;
const ATA_D_MASTER: u8 = 0x00;
const ATA_D_SLAVE: u8 = 0x10;

const ATA_STATUS: u16 = 0x07;
const ATA_S_ERROR: u8 = 0x01;
const ATA_S_DRQ: u8 = 0x08;
const ATA_S_BSY: u8 = 0x80;

const ATA_CMD: u16 = 0x07;
const ATA_C_ATA_IDENTIFY: u8 = 0xec;
const ATA_C_READ: u8 = 0x20;
const ATA_C_WRITE: u8 = 0x30;

const ATA_DEVICE_CONTROL: u16 = 0x206;
const ATA_A_nIEN: u8 = 0x02;
const ATA_A_RESET: u8 = 0x04;
const ATA_A_4BIT: u8 = 0x08;

const ATAPI_MAGIC_LSB: u8 = 0x14;
const ATAPI_MAGIC_MSB: u8 = 0xeb;

const IDE_MAX_CTRL: usize = 2;
const IDE_MAX_DEV_PER_CTRL: usize = 2;
const IDE_PRIMARY_CONTROLLER: c_uint = 0;
const IDE_SECONDARY_CONTROLLER: c_uint = 1;

const IDE_MASTER: c_uint = 0;
const IDE_SLAVE: c_uint = 1;
const IDE_READ: c_int = 0;
const IDE_WRITE: c_int = 1;

const IDE_DEV_NOT_PRESENT: c_uint = 0x42;
const IDE_DEV_ATA: c_uint = 0x43;
const IDE_DEV_ATAPI: c_uint = 0x44;

const IDE_CTRL_NOT_PRESENT: c_uint = 0;
const IDE_CTRL_READY: c_uint = 1;

const HARDDISK_LBA_CAPABLE: c_int = 0x1;

#[repr(C)]
struct IdePartDevice {
    device_ide: *mut IdeDevice,
    partition_info: DskPart,
}

const fn zero_part() -> DskPart {
    DskPart {
        boot: 0,
        tete_debut: 0,
        sect_debut: 0,
        cyl_debut: 0,
        typ: 0,
        tete_fin: 0,
        sect_fin: 0,
        cyl_fin: 0,
        sect_sb: 0,
        taille: 0,
    }
}

const fn init_ide_device(id: c_uint) -> IdeDevice {
    IdeDevice {
        id,
        typ: IDE_DEV_NOT_PRESENT,
        cylinder_nb: 0,
        head_nb: 0,
        sector_per_track: 0,
        block_count: 0,
        blk_size: 0,
        model_name: [0; 41],
        part: [zero_part(); 4],
        ctrl: ptr::null_mut(),
        mutex: ptr::null_mut(),
        flags: 0,
    }
}

static mut CONTROLLERS: [IdeController; IDE_MAX_CTRL] = [
    IdeController {
        id: IDE_PRIMARY_CONTROLLER,
        ioaddr: 0x1F0,
        irq: 14,
        state: IDE_CTRL_NOT_PRESENT,
        devices: [init_ide_device(IDE_MASTER), init_ide_device(IDE_SLAVE)],
    },
    IdeController {
        id: IDE_SECONDARY_CONTROLLER,
        ioaddr: 0x170,
        irq: 15,
        state: IDE_CTRL_NOT_PRESENT,
        devices: [init_ide_device(IDE_MASTER), init_ide_device(IDE_SLAVE)],
    },
];

static mut LIST_OF_DEVICES: *mut BlockDev = ptr::null_mut();

#[unsafe(no_mangle)]
pub extern "C" fn do_hd() {}

unsafe fn ide_init_controller(ctrl: *mut IdeController) -> c_int {
    let mut status0: u8;
    let mut status1: u8;
    let mut mask: c_int = 0;

    unsafe {
        let ioaddr = (*ctrl).ioaddr;
        outb(ATA_D_IBM | ATA_D_MASTER, ioaddr + ATA_DRIVE);
        udelay(1);
        status0 = inb(ioaddr + ATA_STATUS);

        outb(ATA_D_IBM | ATA_D_SLAVE, ioaddr + ATA_DRIVE);
        udelay(1);
        status1 = inb(ioaddr + ATA_STATUS);

        if (status0 & 0xf8) != 0xf8 {
            mask |= 0x01;
        }
        if (status1 & 0xf8) != 0xf8 {
            mask |= 0x02;
        }

        if (status0 & ATA_S_BSY) != 0 && (status1 & ATA_S_BSY) != 0 {
            return 0;
        }
        if mask == 0 {
            return 0;
        }

        outb(ATA_D_IBM | ATA_D_MASTER, ioaddr + ATA_DRIVE);
        udelay(1000);

        outb(ATA_A_nIEN | ATA_A_RESET, ioaddr + ATA_DEVICE_CONTROL);
        udelay(1);
        outb(ATA_A_nIEN, ioaddr + ATA_DEVICE_CONTROL);
        udelay(1);
        let _ = inb(ioaddr + ATA_ERROR);
        outb(ATA_A_4BIT, ioaddr + ATA_DEVICE_CONTROL);
        udelay(1);

        let mut timeout = 0;
        while timeout < 300_000 {
            outb(ATA_D_IBM | ATA_D_MASTER, ioaddr + ATA_DRIVE);
            udelay(1);
            status0 = inb(ioaddr + ATA_STATUS);

            outb(ATA_D_IBM | ATA_D_SLAVE, ioaddr + ATA_DRIVE);
            udelay(1);
            status1 = inb(ioaddr + ATA_STATUS);

            if mask == 0x01 && (status0 & ATA_S_BSY) == 0 {
                break;
            }
            if mask == 0x02 && (status1 & ATA_S_BSY) == 0 {
                break;
            }
            if mask == 0x03 && (status0 & ATA_S_BSY) == 0 && (status1 & ATA_S_BSY) == 0 {
                break;
            }
            udelay(1);
            timeout += 1;
        }

        if (status0 & ATA_S_BSY) != 0 {
            mask &= !0x01;
        }
        if (status1 & ATA_S_BSY) != 0 {
            mask &= !0x02;
        }
        if mask == 0 {
            return 0;
        }

        (*ctrl).state = IDE_CTRL_READY;

        outb(ATA_D_IBM | ATA_D_MASTER, ioaddr + ATA_DRIVE);
        udelay(1);
        if inb(ioaddr + ATA_CYL_LSB) == ATAPI_MAGIC_LSB
            && inb(ioaddr + ATA_CYL_MSB) == ATAPI_MAGIC_MSB
        {
            (*ctrl).devices[IDE_MASTER as usize].typ = IDE_DEV_ATAPI;
        }

        outb(ATA_D_IBM | ATA_D_SLAVE, ioaddr + ATA_DRIVE);
        udelay(1);
        if inb(ioaddr + ATA_CYL_LSB) == ATAPI_MAGIC_LSB
            && inb(ioaddr + ATA_CYL_MSB) == ATAPI_MAGIC_MSB
        {
            (*ctrl).devices[IDE_SLAVE as usize].typ = IDE_DEV_ATAPI;
        }

        if status0 != 0x00 && (*ctrl).devices[IDE_MASTER as usize].typ == IDE_DEV_NOT_PRESENT {
            outb(ATA_D_IBM | ATA_D_MASTER, ioaddr + ATA_DRIVE);
            udelay(1000);
            outb(0x58, ioaddr + ATA_ERROR);
            outb(0xa5, ioaddr + ATA_CYL_LSB);
            if inb(ioaddr + ATA_ERROR) != 0x58 && inb(ioaddr + ATA_CYL_LSB) == 0xa5 {
                (*ctrl).devices[IDE_MASTER as usize].typ = IDE_DEV_ATA;
            }
        }

        if status1 != 0x00 && (*ctrl).devices[IDE_SLAVE as usize].typ == IDE_DEV_NOT_PRESENT {
            outb(ATA_D_IBM | ATA_D_SLAVE, ioaddr + ATA_DRIVE);
            udelay(1000);
            outb(0x58, ioaddr + ATA_ERROR);
            outb(0xa5, ioaddr + ATA_CYL_LSB);
            if inb(ioaddr + ATA_ERROR) != 0x58 && inb(ioaddr + ATA_CYL_LSB) == 0xa5 {
                (*ctrl).devices[IDE_SLAVE as usize].typ = IDE_DEV_ATA;
            }
        }
    }

    0
}

unsafe fn ide_convert_to_ascii(dst: *mut c_char, src: *const u8, len: usize) {
    unsafe {
        let mut i = 0;
        while i < len {
            *dst.add(i) = *src.add(i + 1) as c_char;
            *dst.add(i + 1) = *src.add(i) as c_char;
            i += 2;
        }

        *dst.add(len) = 0;
        let mut k = len;
        while k > 0 {
            let ch = *dst.add(k);
            if ch == 0 {
                k -= 1;
                continue;
            } else if ch == b' ' as c_char {
                *dst.add(k) = 0;
            } else {
                break;
            }
            k -= 1;
        }
    }
}

unsafe fn ide_get_device_info(dev: *mut IdeDevice) -> c_int {
    let mut buffer = [0u16; 256];
    let mut status: u8 = 0;

    unsafe {
        let ioaddr = (*(*dev).ctrl).ioaddr;

        outb(ATA_A_nIEN | ATA_A_4BIT, ioaddr + ATA_DEVICE_CONTROL);
        udelay(1);
        outb(
            ATA_D_IBM
                | if (*dev).id == IDE_MASTER {
                    ATA_D_MASTER
                } else {
                    ATA_D_SLAVE
                },
            ioaddr + ATA_DRIVE,
        );
        outb(ATA_C_ATA_IDENTIFY, ioaddr + ATA_CMD);

        let mut timeout = 0;
        while timeout < 30_000 {
            status = inb(ioaddr + ATA_STATUS);
            if (status & ATA_S_BSY) == 0 {
                break;
            }
            udelay(1);
            timeout += 1;
        }

        if (status & ATA_S_DRQ) == 0 {
            printk(c"[get_drv_infos] DRQ wasn't set after IDENTIFY\n".as_ptr());
            return -1;
        }

        let mut i = 0;
        while i < 256 {
            buffer[i] = inw(ioaddr);
            i += 1;
        }

        let dinfo = buffer.as_ptr() as *const IdeDeviceInfo;
        let cyl = ptr::read_unaligned(&raw const (*dinfo).nb_logical_cylinders);
        let head = ptr::read_unaligned(&raw const (*dinfo).nb_logical_heads);
        let spt = ptr::read_unaligned(&raw const (*dinfo).nb_logical_sectors);
        let caps = ptr::read_unaligned(&raw const (*dinfo).capabilities);
        let maj_ver = ptr::read_unaligned(&raw const (*dinfo).major_version);
        let fvalid = ptr::read_unaligned(&raw const (*dinfo).fields_valid);
        let lba_cap = ptr::read_unaligned(&raw const (*dinfo).lba_capacity);
        let model_num = ptr::read_unaligned(&raw const (*dinfo).model_number);

        (*dev).cylinder_nb = cyl;
        (*dev).head_nb = head;
        (*dev).sector_per_track = spt;
        (*dev).blk_size = 512;

        if spt == 0 || head == 0 || cyl == 0 {
            return -ENOENT;
        }

        (*dev).flags = 0;
        if (caps & (1 << 1)) != 0 && maj_ver != 0 && (fvalid & 1) != 0 && lba_cap != 0 {
            (*dev).flags |= HARDDISK_LBA_CAPABLE;
        }

        if head == 16 && spt == 63 && cyl == 16383 {
            if ((*dev).flags & HARDDISK_LBA_CAPABLE) != 0 {
                (*dev).block_count = lba_cap as c_int;
            } else {
                printk(c"Large hd without LBA ...\n".as_ptr());
            }
        } else {
            (*dev).block_count = (cyl as c_int) * (spt as c_int) * (head as c_int);
        }

        ide_convert_to_ascii((*dev).model_name.as_mut_ptr(), model_num.as_ptr(), 40);
    }
    0
}

unsafe fn ide_init_devices(ctrl: *mut IdeController) -> c_int {
    unsafe {
        if (*ctrl).state == IDE_CTRL_NOT_PRESENT {
            return 0;
        }

        let mut i: usize = 0;
        while i < IDE_MAX_DEV_PER_CTRL {
            let mut name = [0 as c_char; 16];
            let dev = &raw mut (*ctrl).devices[i];

            if (*dev).typ == IDE_DEV_NOT_PRESENT {
                printk(
                    c"[ide] Device %d on ide%d not present\n".as_ptr(),
                    i as c_uint,
                    (*ctrl).id,
                );
                i += 1;
                continue;
            } else if (*dev).typ == IDE_DEV_ATA {
                snprintf(
                    name.as_mut_ptr(),
                    name.len() as c_int,
                    c"ide%dhd%d".as_ptr(),
                    (*ctrl).id,
                    i as c_uint,
                );
                let result = ide_get_device_info(dev);
                if result < 0 {
                    (*dev).typ = IDE_DEV_NOT_PRESENT;
                    i += 1;
                    continue;
                }
                printk(
                    c"[ide] Detected Disk device %s, C/H/S=%d/%d/%d, size=%dMB\n".as_ptr(),
                    name.as_ptr(),
                    (*dev).cylinder_nb as c_int,
                    (*dev).head_nb as c_int,
                    (*dev).sector_per_track as c_int,
                    (*dev).block_count >> 11,
                );
            } else if (*dev).typ == IDE_DEV_ATAPI {
                snprintf(
                    name.as_mut_ptr(),
                    name.len() as c_int,
                    c"ide%dcd%d".as_ptr(),
                    (*ctrl).id,
                    i as c_uint,
                );
                printk(c"[ide] Detected CDROM device %s\n".as_ptr(), name.as_ptr());
            }

            mutex_init(&raw mut (*dev).mutex, UNLOCKED);
            i += 1;
        }
    }
    0
}

unsafe extern "C" fn init_hd(driver: *mut BlockDriver) -> c_int {
    unsafe {
        printk(c"Init of IDE controler ...\n".as_ptr());

        let mut i = 0;
        while i < IDE_MAX_CTRL {
            let ctrl = &raw mut CONTROLLERS[i];
            let mut j = 0;
            while j < IDE_MAX_DEV_PER_CTRL {
                (*ctrl).devices[j].ctrl = ctrl;
                j += 1;
            }

            let res = ide_init_controller(ctrl);
            if res < 0 {
                return res;
            }

            let res = ide_init_devices(ctrl);
            if res < 0 {
                return res;
            }
            i += 1;
        }

        register_devices(driver);
    }
    0
}

unsafe extern "C" fn close_hd(_driver: *mut BlockDriver) -> c_int {
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn get_device_hd(
    param: *const c_char,
    _driver: *mut BlockDriver,
) -> *mut BlockDev {
    unsafe { crate::drivers::devfs::devfs_get_block(param) }
}

unsafe fn register_devices_internal_part(
    dev: *mut IdeDevice,
    name: *const c_char,
    driver: *mut BlockDriver,
    part: DskPart,
    part_number: c_int,
    blk_size: c_int,
    bloc_size_bit: c_int,
) {
    if part.taille == 0 {
        return;
    }

    unsafe {
        let a_block_device_part = kalloc(size_of::<BlockDev>() as c_int) as *mut BlockDev;
        (*a_block_device_part).next = LIST_OF_DEVICES;
        LIST_OF_DEVICES = a_block_device_part;

        let a_ide_part_device =
            kalloc(size_of::<IdePartDevice>() as c_int) as *mut IdePartDevice;
        (*a_ide_part_device).device_ide = dev;
        (*a_ide_part_device).partition_info = part;

        (*a_block_device_part).devfs_open = Some(part_devfs_open);
        (*a_block_device_part).read = Some(part_block_read);
        (*a_block_device_part).write = Some(part_block_write);
        (*a_block_device_part).close = Some(part_block_close);
        (*a_block_device_part).size = part.taille as usize;
        (*a_block_device_part).bloc_size = blk_size as usize;
        (*a_block_device_part).bloc_size_bit = bloc_size_bit;
        (*a_block_device_part).driver = driver;
        (*a_block_device_part).data = a_ide_part_device as *mut c_void;

        let mut aname = [0 as c_char; 20];
        sprintf(aname.as_mut_ptr(), c"%s%d".as_ptr(), name, part_number);
        devfs_register_block(aname.as_ptr(), a_block_device_part);
    }
}

unsafe fn register_devices_internal(
    dev: *mut IdeDevice,
    name: *const c_char,
    driver: *mut BlockDriver,
) {
    unsafe {
        if (*dev).typ == IDE_DEV_NOT_PRESENT {
            return;
        }

        let a_block_device = kalloc(size_of::<BlockDev>() as c_int) as *mut BlockDev;
        (*a_block_device).next = LIST_OF_DEVICES;
        LIST_OF_DEVICES = a_block_device;

        (*a_block_device).bloc_size_bit = -1;
        let mut a_blk_size = (*dev).blk_size;
        while a_blk_size != 0 {
            (*a_block_device).bloc_size_bit += 1;
            a_blk_size >>= 1;
        }

        if (*dev).typ == IDE_DEV_ATA {
            let mut sec_0: Secteur0 = zeroed();
            memset(
                (&raw mut sec_0) as *mut c_void,
                0,
                size_of::<Secteur0>(),
            );
            ide_io_polled_operation(
                dev,
                IDE_READ,
                0,
                0,
                (*dev).blk_size,
                (&raw mut sec_0) as *mut u8,
                ptr::null_mut(),
            );
            let blk_size = (*dev).blk_size;
            let bit = (*a_block_device).bloc_size_bit;
            register_devices_internal_part(
                dev,
                name,
                driver,
                ptr::read_unaligned(&raw const sec_0.part1),
                1,
                blk_size,
                bit,
            );
            register_devices_internal_part(
                dev,
                name,
                driver,
                ptr::read_unaligned(&raw const sec_0.part2),
                2,
                blk_size,
                bit,
            );
            register_devices_internal_part(
                dev,
                name,
                driver,
                ptr::read_unaligned(&raw const sec_0.part3),
                3,
                blk_size,
                bit,
            );
            register_devices_internal_part(
                dev,
                name,
                driver,
                ptr::read_unaligned(&raw const sec_0.part4),
                4,
                blk_size,
                bit,
            );
        }

        (*a_block_device).devfs_open = Some(ide_devfs_open);
        (*a_block_device).read = Some(ide_block_read);
        (*a_block_device).write = Some(ide_block_write);
        (*a_block_device).close = Some(ide_block_close);
        (*a_block_device).size = (*dev).block_count as usize;
        (*a_block_device).bloc_size = (*dev).blk_size as usize;
        (*a_block_device).driver = driver;
        (*a_block_device).data = dev as *mut c_void;

        devfs_register_block(name, a_block_device);
    }
}

unsafe fn register_devices(driver: *mut BlockDriver) -> c_int {
    unsafe {
        register_devices_internal(
            &raw mut CONTROLLERS[0].devices[0],
            c"hda".as_ptr(),
            driver,
        );
        register_devices_internal(
            &raw mut CONTROLLERS[0].devices[1],
            c"hdb".as_ptr(),
            driver,
        );
        register_devices_internal(
            &raw mut CONTROLLERS[1].devices[0],
            c"hdc".as_ptr(),
            driver,
        );
        register_devices_internal(
            &raw mut CONTROLLERS[1].devices[1],
            c"hdd".as_ptr(),
            driver,
        );
    }
    0
}

unsafe fn ide_io_polled_operation(
    dev: *mut IdeDevice,
    op_type: c_int,
    block_start: c_int,
    offset: c_int,
    mut size: c_int,
    mut buffer: *mut u8,
    owner: *mut Process,
) -> c_int {
    unsafe {
        let ctrl = (*dev).ctrl;

        if op_type != IDE_READ && op_type != IDE_WRITE {
            printk(c"type invalid\n".as_ptr());
            return -EINVAL;
        }
        if (*ctrl).state == IDE_CTRL_NOT_PRESENT {
            return -ENXIO;
        }
        if (*ctrl).state != IDE_CTRL_READY {
            return -EBUSY;
        }

        let ioaddr = (*ctrl).ioaddr;
        let cyl_lo: u16;
        let cyl_hi: u16;
        let sect: u16;
        let head: u16;

        if ((*dev).flags & HARDDISK_LBA_CAPABLE) != 0 {
            sect = (block_start & 0xff) as u16;
            cyl_lo = ((block_start >> 8) & 0xff) as u16;
            cyl_hi = ((block_start >> 16) & 0xff) as u16;
            head = (((block_start >> 24) & 0x0f) | 0x40) as u16;
        } else {
            let tracks_per_cyl = ((*dev).head_nb as c_int) * ((*dev).sector_per_track as c_int);
            if tracks_per_cyl == 0 || (*dev).sector_per_track == 0 {
                return -ENXIO;
            }
            let cylinder = block_start / tracks_per_cyl;
            let temp = block_start % tracks_per_cyl;
            cyl_lo = (cylinder & 0xff) as u16;
            cyl_hi = ((cylinder >> 8) & 0xff) as u16;
            head = (temp / ((*dev).sector_per_track as c_int)) as u16;
            sect = ((temp % ((*dev).sector_per_track as c_int)) + 1) as u16;
        }

        outb(ATA_D_IBM | ATA_D_MASTER, ioaddr + ATA_DRIVE);
        udelay(100);
        outb(ATA_A_nIEN | ATA_A_RESET, ioaddr + ATA_DEVICE_CONTROL);
        udelay(100);
        outb(ATA_A_nIEN, ioaddr + ATA_DEVICE_CONTROL);
        let _ = inb(ioaddr + ATA_ERROR);

        let mut timeout = 0;
        let mut status: u8;
        while timeout < 30_000 {
            status = inb(ioaddr + ATA_STATUS);
            if (status & ATA_S_BSY) == 0 {
                break;
            }
            udelay(100);
            timeout += 1;
        }
        if timeout == 30_000 {
            printk(c"[ide] timeout 1\n".as_ptr());
            return -EIO;
        }

        if (inb(ioaddr + ATA_STATUS) & ATA_S_ERROR) != 0 {
            printk(c"err bit set\n".as_ptr());
            return -EIO;
        }

        outb(ATA_A_nIEN | ATA_A_4BIT, ioaddr + ATA_DEVICE_CONTROL);
        outb(1, ioaddr + 1);
        outb(0, ioaddr + ATA_PRECOMP);
        outb(1, ioaddr + ATA_SECTOR_COUNT);
        outb(sect as u8, ioaddr + ATA_SECTOR_NUMBER);
        outb(cyl_lo as u8, ioaddr + ATA_CYL_LSB);
        outb(cyl_hi as u8, ioaddr + ATA_CYL_MSB);
        outb(
            ATA_D_IBM
                | if (*dev).id == IDE_MASTER {
                    ATA_D_MASTER
                } else {
                    ATA_D_SLAVE
                }
                | (head as u8),
            ioaddr + ATA_DRIVE,
        );
        udelay(100);

        if op_type == IDE_READ {
            outb(ATA_C_READ, ioaddr + ATA_CMD);
        } else {
            outb(ATA_C_WRITE, ioaddr + ATA_CMD);
        }

        timeout = 0;
        while timeout < 30_000 {
            status = inb(ioaddr + ATA_STATUS);
            if (status & ATA_S_BSY) == 0 {
                break;
            }
            udelay(100);
            timeout += 1;
        }
        if timeout >= 30_000 {
            printk(c"timeout 2\n".as_ptr());
            return -EIO;
        }

        if (inb(ioaddr + ATA_STATUS) & ATA_S_ERROR) != 0 {
            printk(c"err bit set\n".as_ptr());
            return -EIO;
        }
        if (inb(ioaddr + ATA_STATUS) & ATA_S_DRQ) == 0 {
            printk(c"drq not set\n".as_ptr());
            return -EIO;
        }

        let is_user = !owner.is_null() && (*owner).kernel == 0;
        if op_type == IDE_READ {
            if is_user {
                set_cr3(mm_get_phys_cr3((*owner).space));
            }

            let mut nbread = 0;
            let mut i = 0;
            while i < (offset >> 1) {
                let _ = inw(ioaddr);
                nbread += 1;
                i += 1;
            }

            if (offset & 1) == 1 && size > 0 {
                let w = inw(ioaddr);
                nbread += 1;
                *buffer = (w >> 8) as u8;
                buffer = buffer.add(1);
                size -= 1;
            }

            let bufferw = buffer as *mut u16;
            i = 0;
            while i < (size >> 1) {
                ptr::write_unaligned(bufferw.add(i as usize), inw(ioaddr));
                nbread += 1;
                i += 1;
            }

            if (size & 1) != 0 {
                let w = inw(ioaddr);
                nbread += 1;
                *buffer.add((size - 1) as usize) = (w & 0xff) as u8;
            }

            i = nbread;
            while i < 256 {
                let _ = inw(ioaddr);
                i += 1;
            }

            if is_user {
                get_system_cr3();
            }
        } else {
            if is_user {
                set_cr3(mm_get_phys_cr3((*owner).space));
            }

            let mut nbwrite = 0;
            let mut i = 0;
            while i < (offset >> 1) {
                outw(0, ioaddr);
                nbwrite += 1;
                i += 1;
            }

            if (offset & 1) == 1 && size > 0 {
                let w = ((*buffer as u16) << 8) & 0xff00;
                outw(w, ioaddr);
                nbwrite += 1;
                buffer = buffer.add(1);
                size -= 1;
            }

            let bufferw = buffer as *const u16;
            i = 0;
            while i < (size >> 1) {
                outw(ptr::read_unaligned(bufferw.add(i as usize)), ioaddr);
                nbwrite += 1;
                i += 1;
            }

            if (size & 1) != 0 {
                let w = (*buffer.add((size - 1) as usize)) as u16;
                outw(w, ioaddr);
                nbwrite += 1;
            }

            i = nbwrite;
            while i < 256 {
                outw(0, ioaddr);
                i += 1;
            }

            if is_user {
                get_system_cr3();
            }
        }
    }

    0
}

unsafe fn disk_access_block(
    device: *mut BlockDev,
    p: *mut Process,
    buffer: *mut c_void,
    mut block_offset: c_int,
    byte_offset: c_int,
    byte_size: c_int,
    op_type: c_int,
    partition: c_int,
) -> c_int {
    let mut a_block_offset: c_int = 0;
    let mut a_byte_offset: c_int = 0;
    let mut a_block_number: c_int = 0;
    let mut a_last_byte_size: c_int = 0;

    unsafe {
        if device.is_null() {
            return -ENXIO;
        }
        let device_ide = if partition != 0 {
            let part_device = (*device).data as *mut IdePartDevice;
            if part_device.is_null() {
                return -ENXIO;
            }
            let sect_sb: c_ulong = (*part_device).partition_info.sect_sb;
            block_offset += sect_sb as c_int;
            (*part_device).device_ide
        } else {
            (*device).data as *mut IdeDevice
        };
        if device_ide.is_null()
            || (*device).bloc_size == 0
            || (*device_ide).typ != IDE_DEV_ATA
        {
            return -ENXIO;
        }

        compute_block_offset(
            block_offset,
            byte_offset,
            byte_size,
            device,
            &mut a_block_offset,
            &mut a_byte_offset,
            &mut a_block_number,
            &mut a_last_byte_size,
        );

        let mut a_buffer = buffer as *mut u8;
        let mut access_byte: c_int = 0;
        let blk_size = (*device).bloc_size as c_int;

        if a_byte_offset != 0 {
            mutex_lock((*device_ide).mutex);
            let res = ide_io_polled_operation(
                device_ide,
                op_type,
                a_block_offset,
                a_byte_offset,
                min(blk_size - a_byte_offset, byte_size),
                a_buffer,
                p,
            );
            mutex_unlock((*device_ide).mutex);
            if res < 0 {
                return res;
            }
            if !(byte_size > (blk_size - a_byte_offset)) {
                return byte_size;
            }
            access_byte += blk_size - a_byte_offset;
            a_buffer = a_buffer.add((blk_size - a_byte_offset) as usize);
            a_block_offset += 1;
        }

        let mut i = 0;
        while i < a_block_number {
            mutex_lock((*device_ide).mutex);
            let res = ide_io_polled_operation(
                device_ide,
                op_type,
                a_block_offset,
                0,
                blk_size,
                a_buffer,
                p,
            );
            mutex_unlock((*device_ide).mutex);
            if res < 0 {
                return access_byte;
            }
            access_byte += blk_size;
            a_buffer = a_buffer.add(blk_size as usize);
            a_block_offset += 1;
            i += 1;
        }

        if a_last_byte_size != 0 {
            mutex_lock((*device_ide).mutex);
            let res = ide_io_polled_operation(
                device_ide,
                op_type,
                a_block_offset,
                0,
                a_last_byte_size,
                a_buffer,
                p,
            );
            mutex_unlock((*device_ide).mutex);
            if res < 0 {
                return access_byte;
            }
            access_byte += a_last_byte_size;
        }

        access_byte
    }
}

unsafe extern "C" fn part_devfs_read(dest: *mut c_char, nb: c_int, fich: *mut Fichier) -> c_int {
    unsafe {
        let device = (*fich).data as *mut BlockDev;
        let size = disk_access_block(
            device,
            (*fich).owner,
            dest as *mut c_void,
            0,
            (*fich).pos,
            nb,
            IDE_READ,
            1,
        );
        if size < 0 {
            return size;
        }
        (*fich).pos += size;
        size
    }
}

unsafe extern "C" fn part_devfs_write(
    src: *const c_char,
    nb: c_int,
    fich: *mut Fichier,
) -> c_int {
    unsafe {
        let device = (*fich).data as *mut BlockDev;
        let size = disk_access_block(
            device,
            (*fich).owner,
            src as *mut c_void,
            0,
            (*fich).pos,
            nb,
            IDE_WRITE,
            1,
        );
        if size < 0 {
            return size;
        }
        (*fich).pos += size;
        size
    }
}

unsafe extern "C" fn part_devfs_close(_fich: *mut Fichier) -> c_int {
    0
}

unsafe extern "C" fn part_devfs_open(
    fich: *mut Fichier,
    typ: c_int,
    device: *mut BlockDev,
) -> c_int {
    unsafe {
        (*fich).read = if (typ & O_RDONLY) == O_RDONLY {
            Some(part_devfs_read)
        } else {
            None
        };
        (*fich).write = if (typ & O_WRONLY) == O_WRONLY {
            Some(part_devfs_write)
        } else {
            None
        };
        (*fich).close = Some(part_devfs_close);
        (*fich).ioctl = None;
        (*fich).data = device as *mut c_void;
        (*fich).pos = 0;
    }
    0
}

unsafe extern "C" fn part_block_read(
    block_device: *mut BlockDev,
    dest: *mut Process,
    buffer: *mut c_void,
    block_offset: c_int,
    byte_offset: c_int,
    byte_size: c_int,
) -> c_int {
    unsafe {
        disk_access_block(
            block_device,
            dest,
            buffer,
            block_offset,
            byte_offset,
            byte_size,
            IDE_READ,
            1,
        )
    }
}

unsafe extern "C" fn part_block_write(
    block_device: *mut BlockDev,
    from: *mut Process,
    buffer: *const c_void,
    block_offset: c_int,
    byte_offset: c_int,
    byte_size: c_int,
) -> c_int {
    unsafe {
        disk_access_block(
            block_device,
            from,
            buffer as *mut c_void,
            block_offset,
            byte_offset,
            byte_size,
            IDE_WRITE,
            1,
        )
    }
}

unsafe extern "C" fn part_block_close(block_device: *mut BlockDev) -> c_int {
    unsafe {
        kfree((*block_device).data);
    }
    0
}

unsafe extern "C" fn ide_devfs_read(dest: *mut c_char, nb: c_int, fich: *mut Fichier) -> c_int {
    unsafe {
        let device = (*fich).data as *mut BlockDev;
        let size = disk_access_block(
            device,
            (*fich).owner,
            dest as *mut c_void,
            0,
            (*fich).pos,
            nb,
            IDE_READ,
            0,
        );
        if size < 0 {
            return size;
        }
        (*fich).pos += size;
        size
    }
}

unsafe extern "C" fn ide_devfs_write(src: *const c_char, nb: c_int, fich: *mut Fichier) -> c_int {
    unsafe {
        let device = (*fich).data as *mut BlockDev;
        let size = disk_access_block(
            device,
            (*fich).owner,
            src as *mut c_void,
            0,
            (*fich).pos,
            nb,
            IDE_WRITE,
            0,
        );
        if size < 0 {
            return size;
        }
        (*fich).pos += size;
        size
    }
}

unsafe extern "C" fn ide_devfs_close(_fich: *mut Fichier) -> c_int {
    0
}

unsafe extern "C" fn ide_devfs_open(
    fich: *mut Fichier,
    typ: c_int,
    device: *mut BlockDev,
) -> c_int {
    unsafe {
        (*fich).read = if (typ & O_RDONLY) == O_RDONLY {
            Some(ide_devfs_read)
        } else {
            None
        };
        (*fich).write = if (typ & O_WRONLY) == O_WRONLY {
            Some(ide_devfs_write)
        } else {
            None
        };
        (*fich).close = Some(ide_devfs_close);
        (*fich).ioctl = None;
        (*fich).data = device as *mut c_void;
        (*fich).pos = 0;
    }
    0
}

unsafe extern "C" fn ide_block_read(
    block_device: *mut BlockDev,
    dest: *mut Process,
    buffer: *mut c_void,
    block_offset: c_int,
    byte_offset: c_int,
    byte_size: c_int,
) -> c_int {
    unsafe {
        disk_access_block(
            block_device,
            dest,
            buffer,
            block_offset,
            byte_offset,
            byte_size,
            IDE_READ,
            0,
        )
    }
}

unsafe extern "C" fn ide_block_write(
    block_device: *mut BlockDev,
    from: *mut Process,
    buffer: *const c_void,
    block_offset: c_int,
    byte_offset: c_int,
    byte_size: c_int,
) -> c_int {
    unsafe {
        disk_access_block(
            block_device,
            from,
            buffer as *mut c_void,
            block_offset,
            byte_offset,
            byte_size,
            IDE_WRITE,
            0,
        )
    }
}

unsafe extern "C" fn ide_block_close(_block_device: *mut BlockDev) -> c_int {
    0
}

#[used]
#[unsafe(no_mangle)]
#[unsafe(link_section = ".driver.block")]
pub static mut block_driver_ide: BlockDriver = BlockDriver {
    name: c"hd".as_ptr(),
    init: Some(init_hd),
    close: Some(close_hd),
    get_device: Some(get_device_hd),
    next: ptr::null_mut(),
};
