#![no_std]
#![no_main]

use core::ffi::c_char;
use core::mem::{size_of, zeroed};
use core::ptr;

use barbux_libb::console::getchar;
use barbux_libb::file::{close, open, read, O_RDONLY};
use barbux_libb::println;

barbux_libb::entry!(main);

#[repr(C, packed)]
#[derive(Copy, Clone)]
struct Part {
    boot: u8,
    tete_debut: u8,
    sect_debut: u8,
    cyl_debut: u8,
    typ: u8,
    tete_fin: u8,
    sect_fin: u8,
    cyl_fin: u8,
    sect_sb: u32,
    taille: u32,
}

#[repr(C, packed)]
#[derive(Copy, Clone)]
struct Secteur0 {
    mbr: [u8; 0x1be],
    parts: [Part; 4],
    magic: [u8; 2],
}

const _: () = {
    assert!(size_of::<Part>() == 16);
    assert!(size_of::<Secteur0>() == 512);
};

fn read_part(s0: &Secteur0, idx: usize) -> Part {
    unsafe { ptr::read_unaligned((&raw const s0.parts[idx]) as *const Part) }
}

fn handle_cmd(cmd: u8, s0: &Secteur0) {
    match cmd {
        b'p' => {
            println!("Flags TeteDebut SectDebut CylDebut Type TeteFin SectFin CylFin SectSb Taille");
            for i in 0..4 {
                let p = read_part(s0, i);
                let sb = p.sect_sb;
                let sz = p.taille;
                println!(
                    "{}   {}   {}   {}   {}   {}   {}   {}   {}   {}",
                    p.boot,
                    p.tete_debut,
                    p.sect_debut,
                    p.cyl_debut,
                    p.typ,
                    p.tete_fin,
                    p.sect_fin,
                    p.cyl_fin,
                    sb,
                    sz
                );
            }
        }
        b'n' => {
            for i in 0..4 {
                let p = read_part(s0, i);
                if p.tete_debut == 0 {
                    println!("La partition numero {} sera utilisee", i + 1);
                    return;
                }
            }
            println!("Aucune partition primaire disponible");
        }
        _ => {}
    }
}

fn main() -> i32 {
    loop {
        println!("Disque dur a editer :");
        println!("1) hda");
        println!("2) hdb");
        println!("3) hdc");
        println!("4) hdd");
        println!("q) quitter");
        let lu = unsafe { getchar(1) } as u8;
        let path = match lu {
            b'1' => c"/devfs/hda".as_ptr(),
            b'2' => c"/devfs/hdb".as_ptr(),
            b'3' => c"/devfs/hdc".as_ptr(),
            b'4' => c"/devfs/hdd".as_ptr(),
            b'q' => return 0,
            _ => {
                println!("Erreur");
                continue;
            }
        };
        let hd_desc = unsafe { open(path, O_RDONLY) };
        if hd_desc < 0 {
            println!("Impossible d'ouvrir le disque ({})", hd_desc);
            continue;
        }
        let mut s0: Secteur0 = unsafe { zeroed() };
        let n = unsafe { read(hd_desc, (&raw mut s0) as *mut c_char, 512) };
        unsafe {
            close(hd_desc);
        }
        if n != 512 {
            println!("Erreur de lecture MBR ({})", n);
            continue;
        }

        loop {
            println!("Commande :");
            let cmd = unsafe { getchar(1) } as u8;
            if cmd == b'q' {
                return 0;
            }
            handle_cmd(cmd, &s0);
        }
    }
}
