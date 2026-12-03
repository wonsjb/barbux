use core::ffi::{c_char, c_int};
use core::ptr;

use crate::drivers::console::printk;
use crate::ffi::{block_drivers_beg, block_drivers_end, BlockDev, BlockDriver};
use crate::list::c_strncmp;

static mut FIRST_BLOCK: *mut BlockDriver = ptr::null_mut();

#[unsafe(no_mangle)]
pub unsafe extern "C" fn init_all_block_drivers() {
    unsafe {
        FIRST_BLOCK = ptr::null_mut();
        let mut block_driver_filler = &raw mut FIRST_BLOCK;
        let mut iter = &raw mut block_drivers_beg;
        let end = &raw mut block_drivers_end;

        while (iter as usize) < (end as usize) {
            *block_driver_filler = iter;
            printk(c"Will init block device %s\n".as_ptr(), (*iter).name);
            let res = match (*iter).init {
                Some(f) => f(iter),
                None => -1,
            };
            if res == 0 {
                printk(c"Block device %s init is OK\n".as_ptr(), (*iter).name);
            } else {
                printk(
                    c"Block device %s init failed (return code = %d)\n".as_ptr(),
                    (*iter).name,
                    res,
                );
            }
            block_driver_filler = &raw mut (*iter).next;
            *block_driver_filler = ptr::null_mut();
            iter = iter.add(1);
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn get_first_block() -> *mut BlockDriver {
    unsafe { FIRST_BLOCK }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn get_next_block_driver(driver: *mut BlockDriver) -> *mut BlockDriver {
    if driver.is_null() {
        return ptr::null_mut();
    }
    unsafe { (*driver).next }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn get_block_driver_by_name(name: *const c_char) -> *mut BlockDriver {
    unsafe {
        let mut ablock = FIRST_BLOCK;
        while !ablock.is_null() {
            if c_strncmp(name, (*ablock).name, 255) == 0 {
                return ablock;
            }
            ablock = (*ablock).next;
        }
    }
    ptr::null_mut()
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn compute_block_offset(
    block_offset: c_int,
    byte_offset: c_int,
    byte_size: c_int,
    device: *mut BlockDev,
    oblock_offset: *mut c_int,
    obyte_offset: *mut c_int,
    oblock_number: *mut c_int,
    olast_byte_size: *mut c_int,
) {
    unsafe {
        if device.is_null() || (*device).bloc_size == 0 {
            *olast_byte_size = 0;
            *oblock_number = 0;
            *obyte_offset = 0;
            *oblock_offset = block_offset;
            return;
        }
        let blk_size = (*device).bloc_size as c_int;
        let blk_bits = (*device).bloc_size_bit;
        let a_byte_offset = byte_offset % blk_size;
        let a_block_offset = block_offset + (byte_offset >> blk_bits);
        let a_last_byte_size: c_int;
        let a_block_number: c_int;

        if a_byte_offset == 0 {
            a_last_byte_size = byte_size % blk_size;
            a_block_number = byte_size >> blk_bits;
        } else if byte_size < (blk_size - a_byte_offset) {
            a_last_byte_size = byte_size;
            a_block_number = 0;
        } else {
            let rem = byte_size - (blk_size - a_byte_offset);
            a_last_byte_size = rem % blk_size;
            a_block_number = rem >> blk_bits;
        }

        *olast_byte_size = a_last_byte_size;
        *oblock_number = a_block_number;
        *obyte_offset = a_byte_offset;
        *oblock_offset = a_block_offset;
    }
}
