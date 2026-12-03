use crate::ffi::VfsRep;
use core::ffi::c_int;

#[unsafe(no_mangle)]
pub extern "C" fn ext2_mount(_vfs: *mut VfsRep) -> c_int {
    0
}
