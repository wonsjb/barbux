#![no_std]
#![no_main]

use core::ffi::c_char;
use core::mem::{size_of, zeroed};

use barbux_libb::console::getchar;
use barbux_libb::file::{close, open, read, seek, FROM_BEG, O_RDONLY};
use barbux_libb::println;

barbux_libb::entry!(main);

#[repr(C)]
#[derive(Copy, Clone)]
struct Superblock {
    inodes_count: u32,
    blocks_count: u32,
    reserved_blocks_count: u32,
    free_blocks_count: u32,
    free_inodes_count: u32,
    first_data_block: u32,
    block_size: u32,
    fragment_size: u32,
    blocks_per_group: u32,
    fragments_per_group: u32,
    inodes_per_group: u32,
    mtime: u32,
    wtime: u32,
    mnt_count: u16,
    max_mnt_count: u16,
    magic: u16,
    state: u16,
    errors: u16,
    minor_rev_level: u16,
    last_check: u32,
    checkinterval: u32,
    creator_os: u32,
    rev_level: u32,
    def_resuid: u16,
    def_resgid: u16,
    first_inode: u32,
    inode_size: u16,
    block_group_nr: u16,
    feature_compat: u32,
    feature_incompat: u32,
    feature_ro_compat: u32,
    uuid: [u8; 16],
    volume_name: [u8; 16],
    last_mounted: [u8; 64],
    algorithm_usage_bitmap: u32,
    prealloc_blocks: u8,
    prealloc_dir_blocks: u8,
    padding1: u16,
    reserved: [u32; 76],
}

#[repr(C)]
#[derive(Copy, Clone)]
struct GroupDescriptor {
    block_bitmap: u32,
    inode_bitmap: u32,
    inode_table: u32,
    free_blocks_count: u16,
    free_inodes_count: u16,
    used_dirs_count: u16,
    pad: u16,
    reserved: [u32; 3],
}

const _: () = {
    assert!(size_of::<Superblock>() == 512);
    assert!(size_of::<GroupDescriptor>() == 32);
};

fn main() -> i32 {
    let hd_desc = unsafe { open(c"/devfs/hda".as_ptr(), O_RDONLY) };
    if hd_desc < 0 {
        println!("e2info: impossible d'ouvrir /devfs/hda ({})", hd_desc);
        return 0;
    }

    let mut sb: Superblock = unsafe { zeroed() };
    unsafe {
        seek(hd_desc, 1024, FROM_BEG);
    }
    if unsafe { read(hd_desc, (&raw mut sb) as *mut c_char, 512) } != 512 {
        println!("ERREUR DE LECTURE");
        unsafe {
            close(hd_desc);
        }
        return 0;
    }

    if sb.magic != 0xef53 || sb.blocks_per_group == 0 {
        println!("Partition non ext2 (magic=0x{:04x})", sb.magic);
        unsafe {
            close(hd_desc);
        }
        return 0;
    }

    println!("Nombre d'inodes/blocs : {}/{}", sb.inodes_count, sb.blocks_count);
    println!(
        "Nombre de blocs reserves a uid {}, gid {} : {}",
        sb.def_resuid, sb.def_resgid, sb.reserved_blocks_count
    );
    println!(
        "Nombre d'inodes/blocs libres : {}/{}",
        sb.free_inodes_count, sb.free_blocks_count
    );
    println!("Premier bloc de donnees : {}", sb.first_data_block);
    println!(
        "Taille d'une inode/bloc/fragment : {}/{}/{}",
        sb.inode_size,
        1u32 << (10 + sb.block_size),
        sb.fragment_size
    );
    println!(
        "Nombre d'inodes/blocs/fragments par groupe : {}/{}/{}",
        sb.inodes_per_group, sb.blocks_per_group, sb.fragments_per_group
    );
    println!("Numero magique : 0x{:04x}", sb.magic);
    println!("Revision/Createur : {}.{}/{}", sb.rev_level, sb.minor_rev_level, sb.creator_os);

    let _ = unsafe { getchar(1) };

    let nb_gd = (sb.blocks_count / sb.blocks_per_group) + 1;
    let cur_offset = 1024 + (1i32 << (10 + sb.block_size));
    unsafe {
        seek(hd_desc, cur_offset, FROM_BEG);
    }

    let mut buff = [0u8; 512];
    let gds_per_sec = 512 / size_of::<GroupDescriptor>();
    let mut gd_idx = 0u32;

    while gd_idx < nb_gd {
        if unsafe { read(hd_desc, buff.as_mut_ptr() as *mut c_char, 512) } != 512 {
            println!("Erreur de lecture");
            unsafe {
                close(hd_desc);
            }
            return 0;
        }
        for j in 0..gds_per_sec {
            if gd_idx >= nb_gd {
                break;
            }
            let gd = unsafe {
                core::ptr::read_unaligned(
                    buff.as_ptr().add(j * size_of::<GroupDescriptor>()) as *const GroupDescriptor,
                )
            };
            println!("Group descriptor : {}", gd_idx);
            println!("Bloc du bitmap des blocs : {}", gd.block_bitmap);
            println!("Bloc du bitmap des inodes : {}", gd.inode_bitmap);
            println!("Bloc de la table des inodes : {}", gd.inode_table);
            println!("Inodes libres : {}", gd.free_inodes_count);
            println!("Blocs libres : {}", gd.free_blocks_count);
            println!("Nombre de repertoires : {}", gd.used_dirs_count);
            let _ = unsafe { getchar(1) };
            gd_idx += 1;
        }
    }

    unsafe {
        close(hd_desc);
    }
    0
}
