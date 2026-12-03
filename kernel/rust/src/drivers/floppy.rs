use core::cmp::min;
use core::ffi::{c_char, c_int, c_uint, c_void};
use core::ptr;

use crate::arch::x86_32::interrupt::register_irq;
use crate::arch::x86_32::{get_system_cr3, inb, irq_disable, irq_restore, outb_p, set_cr3};
use crate::drivers::block::compute_block_offset;
use crate::drivers::console::printk;
use crate::drivers::devfs::devfs_register_block;
use crate::drivers::pic::pic_ack_interrupt;
use crate::ffi::{
    c_long, BlockDev, BlockDriver, DmaChannel, DrvGeom, Fichier, FloppyDev, Process, TrapFrame,
    UNLOCKED,
};
use crate::klib::mem::memcpy;
use crate::klib::mutex::{mutex_init, mutex_lock, mutex_unlock};
use crate::mm::memzone::mm_get_phys_cr3;
use crate::process::{go_to_sleep, uninterruptible_sleep, wake_up};
use crate::scheduler::current;

const DG144_HEADS: u8 = 2;
const DG144_TRACKS: u8 = 80;
const DG144_SPT: u8 = 18;
const DG144_GAP3FMT: i32 = 0x54;
const DG144_GAP3RW: i32 = 0x1b;

const DG168_HEADS: u8 = 2;
const DG168_TRACKS: u8 = 80;
const DG168_SPT: u8 = 21;
const DG168_GAP3FMT: i32 = 0x0c;
const DG168_GAP3RW: i32 = 0x1c;

const FDC_DOR: u16 = 0x3f2;
const FDC_MSR: u16 = 0x3f4;
const FDC_DRS: u16 = 0x3f4;
const FDC_DATA: u16 = 0x3f5;
const FDC_DIR: u16 = 0x3f7;
const FDC_CCR: u16 = 0x3f7;

const CMD_SPECIFY: c_int = 0x03;
const CMD_WRITE: c_int = 0xc5;
const CMD_READ: c_int = 0xe6;
const CMD_RECAL: c_int = 0x07;
const CMD_SENSEI: c_int = 0x08;
const CMD_FORMAT: c_int = 0x4d;
const CMD_SEEK: c_int = 0x0f;
const CMD_VERSION: c_int = 0x10;

static mut DONE: c_int = 0;
static mut DCHANGE: c_int = 0;
static mut MOTOR: c_int = 0;
static mut MTICK: c_int = 0;
static mut STATUS: [u8; 7] = [0; 7];
static mut STATSZ: u8 = 0;
static mut SR0: u8 = 0;
static mut FDC_TRACK: c_int = 0xff;
static mut GEOMETRY: DrvGeom = DrvGeom {
    heads: DG144_HEADS,
    tracks: DG144_TRACKS,
    spt: DG144_SPT,
};
static mut TBADDR: c_long = 0;

static mut DEVICE1: FloppyDev = FloppyDev {
    mutex: ptr::null_mut(),
    to_wake: ptr::null_mut(),
};

static mut FLOPPY_DEVICE_1: BlockDev = BlockDev {
    devfs_open: None,
    read: None,
    write: None,
    close: None,
    size: 0,
    bloc_size: 0,
    bloc_size_bit: 0,
    driver: ptr::null_mut(),
    next: ptr::null_mut(),
    data: ptr::null_mut(),
};

static DMAINFO: [DmaChannel; 4] = [
    DmaChannel { page: 0x87, offset: 0x00, length: 0x01 },
    DmaChannel { page: 0x83, offset: 0x02, length: 0x03 },
    DmaChannel { page: 0x81, offset: 0x04, length: 0x05 },
    DmaChannel { page: 0x82, offset: 0x06, length: 0x07 },
];

unsafe extern "C" fn floppy_close_block(_device: *mut BlockDev) -> c_int {
    0
}

unsafe extern "C" fn init_floppy(driver: *mut BlockDriver) -> c_int {
    unsafe {
        TBADDR = alloc_dma_buffer(512);
        mutex_init(&raw mut DEVICE1.mutex, UNLOCKED);

        register_irq(6, Some(floppy_interrupt));
        printk(c"Floppy irq handler installed\n".as_ptr());

        reset(&raw mut DEVICE1);

        let flags = irq_disable();
        sendbyte(CMD_VERSION);
        irq_restore(flags);
        let i = getbyte();

        if i == 0x80 {
            printk(c"NEC765 controller found\n".as_ptr());
        } else {
            printk(c"enhanced controller found\n".as_ptr());
        }
        log_disk(ptr::null_mut(), &raw mut DEVICE1);

        FLOPPY_DEVICE_1.devfs_open = Some(floppy_devfs_open_block);
        FLOPPY_DEVICE_1.read = Some(floppy_read_block);
        FLOPPY_DEVICE_1.write = Some(floppy_write_block);
        FLOPPY_DEVICE_1.close = Some(floppy_close_block);

        FLOPPY_DEVICE_1.size =
            (DG144_SPT as usize) * (DG144_TRACKS as usize) * (DG144_HEADS as usize);
        FLOPPY_DEVICE_1.bloc_size_bit = 9;
        FLOPPY_DEVICE_1.bloc_size = 512;
        FLOPPY_DEVICE_1.driver = driver;
        FLOPPY_DEVICE_1.data = (&raw mut DEVICE1) as *mut c_void;

        devfs_register_block(c"fd0".as_ptr(), &raw mut FLOPPY_DEVICE_1);
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn sendbyte(byte: c_int) {
    unsafe {
        let mut tmo = 0;
        while tmo < 128 {
            let msr = inb(FDC_MSR);
            if (msr & 0xc0) == 0x80 {
                outb_p(byte as u8, FDC_DATA);
                return;
            }
            let _ = inb(0x80);
            tmo += 1;
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn getbyte() -> c_int {
    unsafe {
        let mut tmo = 0;
        while tmo < 128 {
            let msr = inb(FDC_MSR);
            if (msr & 0xd0) == 0xd0 {
                return inb(FDC_DATA) as c_int;
            }
            let _ = inb(0x80);
            tmo += 1;
        }
    }
    -1
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn waitfdc(sensei: c_int) -> c_int {
    let mut time_out = 0;
    unsafe {
        let flags = irq_disable();
        if ptr::read_volatile(&raw const DONE) == 0 {
            time_out = go_to_sleep(1000);
        }
        if ptr::read_volatile(&raw const DONE) != 0 {
            time_out = 0;
        }
        irq_restore(flags);

        STATSZ = 0;
        while (STATSZ < 7) && ((inb(FDC_MSR) & (1 << 4)) != 0) {
            let idx = STATSZ as usize;
            STATUS[idx] = getbyte() as u8;
            STATSZ += 1;
        }

        if sensei != 0 {
            sendbyte(CMD_SENSEI);
            SR0 = getbyte() as u8;
            FDC_TRACK = getbyte();
        }

        ptr::write_volatile(&raw mut DONE, 0);

        if time_out != 0 {
            if (inb(FDC_DIR) & 0x80) != 0 {
                DCHANGE = 1;
            }
            0
        } else {
            1
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn get_floppy_by_irq(_irq: c_int) -> *mut FloppyDev {
    &raw mut DEVICE1
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn floppy_interrupt(interrupt: c_uint, _tf: *mut TrapFrame) {
    unsafe {
        ptr::write_volatile(&raw mut DONE, 1);
        let device = get_floppy_by_irq(interrupt as c_int);
        let p = (*device).to_wake;
        (*device).to_wake = ptr::null_mut();
        if !p.is_null() {
            wake_up(p);
        }
        pic_ack_interrupt(interrupt);
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn block2hts(
    block: c_int,
    head: *mut c_int,
    track: *mut c_int,
    sector: *mut c_int,
) {
    unsafe {
        let spt = GEOMETRY.spt as c_int;
        let heads = GEOMETRY.heads as c_int;
        *head = (block % (spt * heads)) / spt;
        *track = block / (spt * heads);
        *sector = block % spt + 1;
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn reset(device: *mut FloppyDev) {
    unsafe {
        let flags = irq_disable();
        outb_p(0, FDC_DOR);
        MTICK = 0;
        MOTOR = 0;
        outb_p(0, FDC_DRS);

        ptr::write_volatile(&raw mut DONE, 0);
        (*device).to_wake = current;

        outb_p(0x0c, FDC_DOR);
        irq_restore(flags);

        waitfdc(1);
        let mut i = 0;
        while i < 3 {
            sendbyte(CMD_SENSEI);
            SR0 = getbyte() as u8;
            if SR0 != 0x80 {
                FDC_TRACK = getbyte();
            }
            i += 1;
        }

        sendbyte(CMD_SPECIFY);
        sendbyte(0xdf);
        sendbyte(0x02);

        seek(1, device);
        recalibrate(device);

        DCHANGE = 0;
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn diskchange() -> c_int {
    unsafe { DCHANGE }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn motoron() {
    unsafe {
        if MOTOR == 0 {
            outb_p(0x1c, FDC_DOR);
            uninterruptible_sleep(500);
            MOTOR = 1;
        }
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn motoroff() {}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn actual_turnoff() {
    unsafe {
        if MOTOR != 0 {
            outb_p(0x0c, FDC_DOR);
            MOTOR = 0;
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn recalibrate(device: *mut FloppyDev) {
    unsafe {
        motoron();
        let flags = irq_disable();
        ptr::write_volatile(&raw mut DONE, 0);
        (*device).to_wake = current;
        sendbyte(CMD_RECAL);
        sendbyte(0);
        irq_restore(flags);

        waitfdc(1);
        motoroff();
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn seek(track: c_int, device: *mut FloppyDev) -> c_int {
    unsafe {
        if FDC_TRACK == track {
            return 1;
        }
        motoron();

        let flags = irq_disable();
        ptr::write_volatile(&raw mut DONE, 0);
        (*device).to_wake = current;
        sendbyte(CMD_SEEK);
        sendbyte(0);
        sendbyte(track);
        irq_restore(flags);

        if waitfdc(1) == 0 {
            printk(c"seek(): warning: floppy device timeout\n".as_ptr());
            return 0;
        }

        uninterruptible_sleep(15);
        motoroff();

        if SR0 != 0x20 || FDC_TRACK != track {
            0
        } else {
            1
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn log_disk(g: *mut DrvGeom, device: *mut FloppyDev) -> c_int {
    unsafe {
        reset(device);

        GEOMETRY.heads = DG168_HEADS;
        GEOMETRY.tracks = DG168_TRACKS;
        GEOMETRY.spt = DG168_SPT;

        if read_block(20, ptr::null_mut(), device) != 0 {
            if !g.is_null() {
                *g = GEOMETRY;
            }
            return 1;
        }

        GEOMETRY.heads = DG144_HEADS;
        GEOMETRY.tracks = DG144_TRACKS;
        GEOMETRY.spt = DG144_SPT;

        if read_block(17, ptr::null_mut(), device) != 0 {
            if !g.is_null() {
                *g = GEOMETRY;
            }
            return 1;
        }
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn read_block(
    block: c_int,
    blockbuff: *mut c_char,
    device: *mut FloppyDev,
) -> c_int {
    unsafe {
        mutex_lock((*device).mutex);
        let i = fdc_rw(block, blockbuff, 1, 0, 512, ptr::null_mut(), device);
        mutex_unlock((*device).mutex);
        i
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn write_block(
    block: c_int,
    blockbuff: *mut c_char,
    device: *mut FloppyDev,
) -> c_int {
    unsafe {
        mutex_lock((*device).mutex);
        let i = fdc_rw(block, blockbuff, 0, 0, 512, ptr::null_mut(), device);
        mutex_unlock((*device).mutex);
        i
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn floppy_read(dest: *mut c_char, nb: c_int, fich: *mut Fichier) -> c_int {
    unsafe {
        let device = (*fich).data as *mut BlockDev;
        let read_fn = (*device).read.unwrap();
        let size = read_fn(device, (*fich).owner, dest as *mut c_void, 0, (*fich).pos, nb);
        if size < 0 {
            return size;
        }
        (*fich).pos += size;
        size
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn floppy_write(
    dest: *const c_char,
    nb: c_int,
    fich: *mut Fichier,
) -> c_int {
    unsafe {
        let device = (*fich).data as *mut BlockDev;
        let write_fn = (*device).write.unwrap();
        let size = write_fn(device, (*fich).owner, dest as *const c_void, 0, (*fich).pos, nb);
        if size < 0 {
            return size;
        }
        (*fich).pos += size;
        size
    }
}

unsafe fn floppy_access_block(
    device: *mut BlockDev,
    p: *mut Process,
    buffer: *mut c_void,
    block_offset: c_int,
    byte_offset: c_int,
    byte_size: c_int,
    read: c_int,
) -> c_int {
    let mut a_block_offset: c_int = 0;
    let mut a_byte_offset: c_int = 0;
    let mut a_block_number: c_int = 0;
    let mut a_last_byte_size: c_int = 0;

    unsafe {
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

        let mut a_buffer = buffer as *mut c_char;
        let mut read_byte: c_int = 0;
        let a_device = (*device).data as *mut FloppyDev;
        let blk_size = (*device).bloc_size as c_int;

        if a_byte_offset != 0 {
            mutex_lock((*a_device).mutex);
            let res = fdc_rw(
                a_block_offset,
                a_buffer,
                read,
                a_byte_offset,
                min(blk_size - a_byte_offset, byte_size),
                p,
                a_device,
            );
            mutex_unlock((*a_device).mutex);
            if res == 0 {
                return 0;
            }
            if !(byte_size > (blk_size - a_byte_offset)) {
                return byte_size;
            }
            read_byte += blk_size - a_byte_offset;
            a_buffer = a_buffer.add((blk_size - a_byte_offset) as usize);
            a_block_offset += 1;
        }

        let mut i = 0;
        while i < a_block_number {
            mutex_lock((*a_device).mutex);
            let res = fdc_rw(a_block_offset, a_buffer, read, 0, blk_size, p, a_device);
            mutex_unlock((*a_device).mutex);
            if res == 0 {
                return read_byte;
            }
            read_byte += blk_size;
            a_buffer = a_buffer.add(blk_size as usize);
            a_block_offset += 1;
            i += 1;
        }

        if a_last_byte_size != 0 {
            mutex_lock((*a_device).mutex);
            let res = fdc_rw(
                a_block_offset,
                a_buffer,
                read,
                0,
                a_last_byte_size,
                p,
                a_device,
            );
            mutex_unlock((*a_device).mutex);
            if res == 0 {
                return read_byte;
            }
            read_byte += a_last_byte_size;
        }

        read_byte
    }
}

unsafe extern "C" fn floppy_read_block(
    device: *mut BlockDev,
    dest: *mut Process,
    buffer: *mut c_void,
    block_offset: c_int,
    byte_offset: c_int,
    byte_size: c_int,
) -> c_int {
    unsafe { floppy_access_block(device, dest, buffer, block_offset, byte_offset, byte_size, 1) }
}

unsafe extern "C" fn floppy_write_block(
    device: *mut BlockDev,
    from: *mut Process,
    buffer: *const c_void,
    block_offset: c_int,
    byte_offset: c_int,
    byte_size: c_int,
) -> c_int {
    unsafe {
        floppy_access_block(
            device,
            from,
            buffer as *mut c_void,
            block_offset,
            byte_offset,
            byte_size,
            0,
        )
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn floppy_close(_fich: *mut Fichier) -> c_int {
    0
}

unsafe extern "C" fn floppy_devfs_open_block(
    fich: *mut Fichier,
    _typ: c_int,
    device: *mut BlockDev,
) -> c_int {
    unsafe {
        (*fich).data = device as *mut c_void;
        (*fich).pos = 0;
        (*fich).read = Some(floppy_read);
        (*fich).close = Some(floppy_close);
        (*fich).write = Some(floppy_write);
        (*fich).ioctl = None;
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn fdc_rw(
    block: c_int,
    blockbuff: *mut c_char,
    read: c_int,
    offset: c_int,
    size: c_int,
    p: *mut Process,
    device: *mut FloppyDev,
) -> c_int {
    let mut head: c_int = 0;
    let mut track: c_int = 0;
    let mut sector: c_int = 0;

    unsafe {
        block2hts(block, &mut head, &mut track, &mut sector);

        if read == 0 && !blockbuff.is_null() {
            let kernel = p.is_null() || (*p).kernel != 0;
            if !kernel {
                set_cr3(mm_get_phys_cr3((*p).space));
            }
            memcpy(
                ((TBADDR + offset) as usize) as *mut c_void,
                blockbuff as *const c_void,
                size as usize,
            );
            if !kernel {
                get_system_cr3();
            }
        }

        let mut tries = 0;
        while tries < 3 {
            if (inb(FDC_DIR) & 0x80) != 0 {
                DCHANGE = 1;
                seek(1, device);
                recalibrate(device);
                motoroff();
                return 0;
            }

            if seek(track, device) == 0 {
                motoroff();
                printk(c"fdc_rw(): warning: track seek failed\n".as_ptr());
                return 0;
            }

            outb_p(0, FDC_CCR);
            motoron();

            let flags = irq_disable();
            ptr::write_volatile(&raw mut DONE, 0);
            (*device).to_wake = current;
            if read != 0 {
                dma_xfer(2, TBADDR, 512, 0);
                sendbyte(CMD_READ);
            } else {
                dma_xfer(2, TBADDR, 512, 1);
                sendbyte(CMD_WRITE);
            }

            sendbyte(head << 2);
            sendbyte(track);
            sendbyte(head);
            sendbyte(sector);
            sendbyte(2);
            sendbyte(GEOMETRY.spt as c_int);
            if GEOMETRY.spt == DG144_SPT {
                sendbyte(DG144_GAP3RW);
            } else {
                sendbyte(DG168_GAP3RW);
            }
            sendbyte(0xff);
            irq_restore(flags);

            waitfdc(0);
            motoroff();

            if (STATUS[0] & 0xc0) == 0 {
                break;
            }

            recalibrate(device);
            tries += 1;
        }

        if read != 0 && !blockbuff.is_null() {
            let kernel = p.is_null() || (*p).kernel != 0;
            if !kernel {
                set_cr3(mm_get_phys_cr3((*p).space));
            }
            memcpy(
                blockbuff as *mut c_void,
                ((TBADDR + offset) as usize) as *const c_void,
                size as usize,
            );
            if !kernel {
                get_system_cr3();
            }
        }

        if tries != 3 {
            1
        } else {
            printk(c"fdc_rw(): warning: track seek failed\n".as_ptr());
            0
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn format_track(
    track: u8,
    g: *mut DrvGeom,
    device: *mut FloppyDev,
) -> c_int {
    let mut tmpbuff = [0u8; 256];

    unsafe {
        (*device).to_wake = current;

        let spt = (*g).spt;
        let heads = (*g).heads;
        if spt != DG144_SPT && spt != DG168_SPT {
            return 0;
        }

        motoron();
        outb_p(0, FDC_CCR);
        seek(track as c_int, device);

        let mut split = spt / 2;
        if (spt & 1) != 0 {
            split += 1;
        }

        let mut h: u8 = 0;
        while h < heads {
            if (inb(FDC_DIR) & 0x80) != 0 {
                DCHANGE = 1;
                seek(1, device);
                recalibrate(device);
                motoroff();
                return 0;
            }

            let mut i = 0usize;
            let mut r: u8 = 0;
            while r < spt {
                let mut r_id: i16 = (r as i16) / 2 + 1;
                if (r & 1) != 0 {
                    r_id += split as i16;
                }
                if (h & 1) != 0 {
                    r_id -= 2;
                    if r_id < 1 {
                        r_id += spt as i16;
                    }
                }
                if (track & 1) != 0 {
                    r_id -= (spt / 2) as i16;
                    if r_id < 1 {
                        r_id += spt as i16;
                    }
                }

                tmpbuff[i] = track;
                tmpbuff[i + 1] = h;
                tmpbuff[i + 2] = r_id as u8;
                tmpbuff[i + 3] = 2;
                i += 4;
                r += 1;
            }

            memcpy(
                (TBADDR as usize) as *mut c_void,
                tmpbuff.as_ptr() as *const c_void,
                i,
            );

            let flags = irq_disable();
            ptr::write_volatile(&raw mut DONE, 0);
            (*device).to_wake = current;
            dma_xfer(2, TBADDR, i as c_int, 1);

            sendbyte(CMD_FORMAT);
            sendbyte((h as c_int) << 2);
            sendbyte(2);
            sendbyte(spt as c_int);
            if spt == DG144_SPT {
                sendbyte(DG144_GAP3FMT);
            } else {
                sendbyte(DG168_GAP3FMT);
            }
            sendbyte(0);
            irq_restore(flags);

            if waitfdc(0) == 0 {
                return 0;
            }
            if (STATUS[0] & 0xc0) != 0 {
                motoroff();
                return 0;
            }

            h += 1;
        }

        motoroff();
    }
    1
}

#[unsafe(no_mangle)]
pub extern "C" fn alloc_dma_buffer(_size: c_int) -> c_long {
    0xFE00
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn dma_xfer(
    channel: c_int,
    physaddr: c_long,
    mut length: c_int,
    read: c_int,
) {
    if !(0..=3).contains(&channel) {
        return;
    }
    let ch = channel as usize;
    let page = ((physaddr >> 16) & 0xff) as u8;
    let offset = (physaddr & 0xffff) as u32;
    length -= 1;

    unsafe {
        outb_p((channel | 4) as u8, 0x0a);
        outb_p(0, 0x0c);
        outb_p(((if read != 0 { 0x48 } else { 0x44 }) + channel) as u8, 0x0b);
        outb_p(page, DMAINFO[ch].page as u16);
        outb_p((offset & 0xff) as u8, DMAINFO[ch].offset as u16);
        outb_p(((offset >> 8) & 0xff) as u8, DMAINFO[ch].offset as u16);
        outb_p((length & 0xff) as u8, DMAINFO[ch].length as u16);
        outb_p(((length >> 8) & 0xff) as u8, DMAINFO[ch].length as u16);
        outb_p(channel as u8, 0x0a);
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn format_floppy(device: *mut FloppyDev) -> c_int {
    let mut geom = DrvGeom {
        heads: 0,
        tracks: 0,
        spt: 0,
    };
    unsafe {
        log_disk(&mut geom, device);
        let mut i: u8 = 0;
        while i < geom.tracks {
            if format_track(i, &mut geom, device) == 0 {
                if diskchange() != 0 {
                    printk(c"diskchange - abort!\n".as_ptr());
                } else {
                    printk(c"\nerror!\n".as_ptr());
                }
                return 1;
            }
            printk(c"formatted track %d\n".as_ptr(), i as c_int);
            i += 1;
        }
    }
    0
}

unsafe extern "C" fn get_floppy_device(
    _param: *const c_char,
    _device: *mut BlockDriver,
) -> *mut BlockDev {
    &raw mut FLOPPY_DEVICE_1
}

#[used]
#[unsafe(no_mangle)]
#[unsafe(link_section = ".driver.block")]
pub static mut floppy_driver: BlockDriver = BlockDriver {
    name: c"floppy".as_ptr(),
    init: Some(init_floppy),
    close: None,
    get_device: Some(get_floppy_device),
    next: ptr::null_mut(),
};
