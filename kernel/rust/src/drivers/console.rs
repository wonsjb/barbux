use core::ffi::{c_char, c_int, c_void};
use core::mem::size_of;
use core::ptr;

use crate::arch::x86_32::{get_system_cr3, get_user_cr3, irq_disable, irq_restore};
use crate::drivers::video::{copy2video, cursorxy, early_console_init, early_print, printxy};
use crate::ffi::{
    Console, Fichier, MutexStruct, Process, ALL_READ, CONSOLE_BUFFER_SIZE, IOCTL_BLOCK,
    IOCTL_ECHO, IOCTL_NOBLOCK, IOCTL_NOECHO, IOCTL_NOSCROLL, IOCTL_SCROLL, O_RDONLY, O_WRONLY,
    UNLOCKED, WRITE_NO_BLOC,
};
use crate::fs::fichier::get_file_descriptor;
use crate::klib::file::{creer_file, destroy_file, file_read, file_read_nobloc, file_write};
use crate::klib::mutex::mutex_init;
use crate::klib::vsprintf::{sprintf, vsprintf};
use crate::mm::kalloc::{kalloc, kfree};

#[unsafe(no_mangle)]
pub static mut Console: *mut Console = ptr::null_mut();

#[unsafe(no_mangle)]
pub static mut derniere_console_utilisee: *mut Console = ptr::null_mut();

#[unsafe(no_mangle)]
pub static mut mutex_printk: *mut MutexStruct = ptr::null_mut();

#[unsafe(no_mangle)]
pub static mut console_initialized: c_int = 0;

static mut CURRENT_CONSOLE: c_int = 0;
static mut SUPER_CONS: c_int = 0;
static mut PRINTK_BUF: [c_char; 512] = [0; 512];
static mut EARLY_BUF: [c_char; 512] = [0; 512];
static mut EARLY_PRINTK_CALLED: c_int = 0;

#[unsafe(no_mangle)]
pub unsafe extern "C" fn set_owner(i: c_int, pid: c_int) -> c_int {
    unsafe {
        let c = get_console(i);
        if c.is_null() {
            return -1;
        }
        (*c).owner = pid;
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn get_owner(i: c_int) -> c_int {
    unsafe {
        let c = get_console(i);
        if c.is_null() {
            return -1;
        }
        (*c).owner
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn is_pending(i: c_int) -> c_int {
    unsafe {
        let c = get_console(i);
        if c.is_null() {
            return -1;
        }
        (!(*c).pending.is_null()) as c_int
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn get_pending(i: c_int) -> *mut Process {
    unsafe {
        let c = get_console(i);
        if c.is_null() {
            return ptr::null_mut();
        }
        (*c).pending
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn set_pending(i: c_int, pend: *mut Process) -> c_int {
    unsafe {
        let c = get_console(i);
        if c.is_null() {
            return -1;
        }
        (*c).pending = pend;
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn getchar_clavier(i: c_int) -> c_char {
    unsafe {
        let c = get_console(i);
        if (*c).touche_in_buffer == 0 {
            return -1;
        }
        let buf = (*c).buffer_clavier[(*c).pos_lire as usize];
        (*c).pos_lire += 1;
        if (*c).pos_lire == CONSOLE_BUFFER_SIZE as c_int {
            (*c).pos_lire = 0;
        }
        (*c).touche_in_buffer -= 1;
        buf
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn putchar_clavier(car: c_char, i: c_int) -> c_int {
    unsafe {
        let flags = irq_disable();
        let c = get_console(i);
        if c.is_null() {
            irq_restore(flags);
            return -1;
        }
        let ival = (car as u8) as usize;
        if (*c).echo == 1 {
            putchar(i, car);
        }
        file_write((*c).clavier, ival as *mut c_void);
        irq_restore(flags);
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn get_current_console() -> c_int {
    unsafe { CURRENT_CONSOLE }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn set_current_console(i: c_int) -> c_int {
    unsafe {
        let flags = irq_disable();
        let c = get_console(i);
        if c.is_null() {
            irq_restore(flags);
            return -1;
        }
        CURRENT_CONSOLE = i;
        flush_console(c);
        irq_restore(flags);
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn init_console() {
    unsafe {
        mutex_init(&raw mut mutex_printk, UNLOCKED);
        let c = kalloc(size_of::<Console>() as c_int) as *mut Console;
        Console = c;
        (*c).couleur = kalloc(2000) as *mut c_char;
        (*c).video = kalloc(2000) as *mut c_char;
        (*c).x = 1;
        (*c).y = 1;
        (*c).prev = c;
        (*c).suiv = c;
        (*c).numero = 0;
        derniere_console_utilisee = c;
        set_current_console(0);
        (*c).current_couleur = 0x07;
        (*c).wait = 0;
        clear_console(0);
        (*c).touche_in_buffer = 0;
        (*c).pos_lire = 0;
        (*c).pos_ecrire = 0;
        (*c).pending = ptr::null_mut();
        (*c).echo = 0;
        (*c).scroll = 1;
        (*c).clavier = creer_file(ALL_READ | WRITE_NO_BLOC, 10);
        console_initialized = 1;
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn video_close(_file: *mut Fichier) -> c_int {
    0
}

#[unsafe(no_mangle)]
pub extern "C" fn video_ioctl(_call: c_int, _param: *mut c_void, _fich: *mut Fichier) -> c_int {
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn video_open(param: c_int, p: *mut Process, typ: c_int) -> c_int {
    unsafe {
        if param == 2 {
            return tty_open((*p).console, p, typ);
        }
        let file = get_file_descriptor(p);
        if file.is_null() {
            return -1;
        }
        if param == 1 {
            (*file).read = None;
            (*file).write = None;
            (*file).close = Some(video_close);
            (*file).ioctl = Some(video_ioctl);
            return (*file).nb;
        }
    }
    -1
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn tty_open(param: c_int, p: *mut Process, typ: c_int) -> c_int {
    unsafe {
        let file = get_file_descriptor(p);
        if file.is_null() {
            return -1;
        }
        (*file).read = if (typ & O_RDONLY) != 0 {
            Some(user_console_read)
        } else {
            None
        };
        (*file).write = if (typ & O_WRONLY) != 0 {
            Some(user_console_write)
        } else {
            None
        };
        (*file).ioctl = Some(user_console_ioctl);
        (*file).close = Some(user_console_close);
        (*file).data = get_console(param) as *mut c_void;
        (*file).block = 1;
        (*file).timeout = 0;
        (*file).nb
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn init_console_drivers() {}

unsafe fn get_first_libre_console(prevnew: &mut *mut Console) -> c_int {
    unsafe {
        let mut i: c_int = 1;
        let mut c = (*Console).suiv;
        while i == (*c).numero {
            i += 1;
            c = (*c).suiv;
        }
        *prevnew = (*c).prev;
        i
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn add_console() -> c_int {
    let mut buf = [0 as c_char; 50];
    let mut prev: *mut Console = ptr::null_mut();

    unsafe {
        let curr = kalloc(size_of::<Console>() as c_int) as *mut Console;
        if curr.is_null() {
            return -1;
        }
        (*curr).video = kalloc(2000) as *mut c_char;
        (*curr).couleur = kalloc(2000) as *mut c_char;
        (*curr).clavier = creer_file(ALL_READ | WRITE_NO_BLOC, 10);
        if (*curr).video.is_null() || (*curr).couleur.is_null() || (*curr).clavier.is_null() {
            if !(*curr).video.is_null() {
                kfree((*curr).video as *mut c_void);
            }
            if !(*curr).couleur.is_null() {
                kfree((*curr).couleur as *mut c_void);
            }
            if !(*curr).clavier.is_null() {
                destroy_file((*curr).clavier);
            }
            kfree(curr as *mut c_void);
            return -1;
        }

        let flags = irq_disable();
        let i = get_first_libre_console(&mut prev);
        let suiv = (*prev).suiv;
        (*curr).x = 1;
        (*curr).y = 1;
        (*curr).current_couleur = 0x07;
        (*curr).touche_in_buffer = 0;
        (*curr).pos_lire = 0;
        (*curr).pos_ecrire = 0;
        (*curr).prev = prev;
        (*curr).suiv = suiv;
        (*curr).numero = i;
        (*curr).wait = 0;
        (*curr).pending = ptr::null_mut();
        (*prev).suiv = curr;
        (*suiv).prev = curr;
        (*curr).echo = 0;
        (*curr).scroll = 1;
        clear_console(i);
        irq_restore(flags);

        sprintf(buf.as_mut_ptr(), c"tty%d".as_ptr(), i);
        i
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn get_console(i: c_int) -> *mut Console {
    unsafe {
        if i == 0 {
            return Console;
        }
        let mut c = (*Console).suiv;
        while (*c).numero != 0 {
            if (*c).numero == i {
                return c;
            }
            c = (*c).suiv;
        }
    }
    ptr::null_mut()
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn del_console(i: c_int) -> c_int {
    if i == 0 {
        return -1;
    }
    unsafe {
        let flags = irq_disable();
        let c = get_console(i);
        if c.is_null() {
            irq_restore(flags);
            return -1;
        }
        (*(*c).prev).suiv = (*c).suiv;
        (*(*c).suiv).prev = (*c).prev;
        if derniere_console_utilisee == c {
            derniere_console_utilisee = (*c).suiv;
        }
        if CURRENT_CONSOLE == i {
            CURRENT_CONSOLE = 0;
            flush_console(Console);
        }
        irq_restore(flags);
        kfree((*c).video as *mut c_void);
        kfree((*c).couleur as *mut c_void);
        destroy_file((*c).clavier);
        kfree(c as *mut c_void);
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn clear_console(i: c_int) -> c_int {
    unsafe {
        let flags = irq_disable();
        let c = get_console(i);
        if c.is_null() {
            irq_restore(flags);
            return -1;
        }
        let coul = (*c).current_couleur;
        derniere_console_utilisee = c;
        let mut j = 0;
        while j < 2000 {
            *(*c).video.add(j) = b' ' as c_char;
            *(*c).couleur.add(j) = coul;
            j += 1;
        }
        (*c).x = 1;
        (*c).y = 1;
        if (*c).numero == get_current_console() {
            flush_console(c);
        }
        irq_restore(flags);
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn get_console_xy(i: c_int, x: *mut c_int, y: *mut c_int) -> c_int {
    unsafe {
        let c = get_console(i);
        if c.is_null() {
            return -1;
        }
        derniere_console_utilisee = c;
        *x = (*c).x;
        *y = (*c).y;
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn set_console_xy(i: c_int, mut x: c_int, mut y: c_int) -> c_int {
    unsafe {
        let flags = irq_disable();
        let c = get_console(i);
        if c.is_null() {
            irq_restore(flags);
            return -1;
        }
        if x < 1 {
            x = 1;
        }
        if x > 80 {
            x = 80;
        }
        if y < 1 {
            y = 1;
        }
        if y > 25 {
            y = 25;
        }
        derniere_console_utilisee = c;
        (*c).x = x;
        (*c).y = y;
        irq_restore(flags);
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn decale(c: *mut Console) {
    unsafe {
        if (*c).scroll == 0 {
            return;
        }
        let mut i = 0;
        while i < 1920 {
            *(*c).video.add(i) = *(*c).video.add(i + 80);
            *(*c).couleur.add(i) = *(*c).couleur.add(i + 80);
            i += 1;
        }
        while i < 2000 {
            *(*c).video.add(i) = b' ' as c_char;
            *(*c).couleur.add(i) = (*c).current_couleur;
            i += 1;
        }
        if (*c).numero == get_current_console() {
            flush_console(c);
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn flush_console(c: *mut Console) -> c_int {
    unsafe {
        copy2video((*c).video, (*c).couleur);
        cursorxy((*c).x, (*c).y);
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn _putchar(c: *mut Console, ch: c_char, j: c_int) -> c_int {
    unsafe {
        let i = ((*c).y - 1) * 80 + ((*c).x - 1);
        if !(0..2000).contains(&i) {
            return -1;
        }
        *(*c).video.add(i as usize) = ch;
        *(*c).couleur.add(i as usize) = (*c).current_couleur;
        if j == get_current_console() {
            printxy(ch, (*c).x - 1, (*c).y - 1, (*c).current_couleur);
            cursorxy((*c).x + 1, (*c).y);
        }
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn putchar(i: c_int, ch: c_char) -> c_int {
    unsafe {
        let flags = irq_disable();
        let c = get_console(i);
        if c.is_null() {
            irq_restore(flags);
            return -1;
        }
        derniere_console_utilisee = c;

        if (*c).wait != 0 {
            match (*c).wait {
                1 => {
                    (*c).current_couleur = ch;
                    (*c).wait = 0;
                    irq_restore(flags);
                    return 1;
                }
                _ => {
                    irq_restore(flags);
                    return -1;
                }
            }
        }

        let chu = ch as u8;
        if chu == b'\n' {
            if (*c).y < 25 {
                (*c).y += 1;
            } else {
                decale(c);
            }
            (*c).x = 1;
            if i == CURRENT_CONSOLE {
                cursorxy((*c).x, (*c).y);
            }
            irq_restore(flags);
            return 1;
        } else if chu == 127 {
            if (*c).x > 1 {
                (*c).x -= 1;
            }
            _putchar(c, b' ' as c_char, i);
            if i == CURRENT_CONSOLE {
                cursorxy((*c).x, (*c).y);
            }
            irq_restore(flags);
            return 1;
        } else if chu == 27 {
            (*c).current_couleur = ch;
            (*c).wait = 1;
            irq_restore(flags);
            return 1;
        } else {
            _putchar(c, ch, i);
            if (*c).x < 80 {
                (*c).x += 1;
            } else {
                if (*c).y < 25 {
                    (*c).y += 1;
                } else {
                    decale(c);
                }
                (*c).x = 1;
                if i == CURRENT_CONSOLE {
                    cursorxy((*c).x, (*c).y);
                }
            }
            irq_restore(flags);
            return 1;
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn text(i: c_int, a: *mut c_char) -> c_int {
    let mut b = a;
    unsafe {
        while *b != 0 {
            if putchar(i, *b) == -1 {
                return -1;
            }
            b = b.add(1);
        }
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn user_console_read(
    buffer: *mut c_char,
    nb: c_int,
    fich: *mut Fichier,
) -> c_int {
    unsafe {
        let cons = (*fich).data as *mut Console;
        SUPER_CONS = (*cons).numero;
        let mut b = buffer;
        let mut i = 0;

        if (*fich).block == 1 {
            while i < nb {
                let ival = file_read((*cons).clavier) as usize;
                let ch = (ival & 0xff) as u8 as c_char;
                get_user_cr3();
                ptr::write_volatile(b, ch);
                get_system_cr3();
                b = b.add(1);
                i += 1;
            }
            nb
        } else {
            let mut ival_ptr: *mut c_void = ptr::null_mut();
            while i < nb {
                if file_read_nobloc((*cons).clavier, &mut ival_ptr) == 0 {
                    return i;
                }
                let ch = ((ival_ptr as usize) & 0xff) as u8 as c_char;
                get_user_cr3();
                ptr::write_volatile(b, ch);
                get_system_cr3();
                b = b.add(1);
                i += 1;
            }
            nb
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn user_console_write(
    buffer: *const c_char,
    nb: c_int,
    fich: *mut Fichier,
) -> c_int {
    unsafe {
        let mut b = buffer;
        let cons = (*fich).data as *mut Console;
        let mut i = 0;
        while i < nb {
            get_user_cr3();
            let c = ptr::read_volatile(b);
            get_system_cr3();
            if putchar((*cons).numero, c) == -1 {
                return i;
            }
            b = b.add(1);
            i += 1;
        }
    }
    nb
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn user_console_ioctl(
    call: c_int,
    _param: *mut c_void,
    fich: *mut Fichier,
) -> c_int {
    unsafe {
        let cons = (*fich).data as *mut Console;
        match call {
            IOCTL_NOECHO => (*cons).echo = 0,
            IOCTL_ECHO => (*cons).echo = 1,
            IOCTL_BLOCK => (*fich).block = 1,
            IOCTL_NOBLOCK => (*fich).block = 0,
            IOCTL_NOSCROLL => (*cons).scroll = 0,
            IOCTL_SCROLL => (*cons).scroll = 1,
            _ => {}
        }
    }
    0
}

#[unsafe(no_mangle)]
pub extern "C" fn user_console_close(_fich: *mut Fichier) -> c_int {
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn printk(fmt: *const c_char, args: ...) -> c_int {
    unsafe {
        let flags = irq_disable();
        let buf = (&raw mut PRINTK_BUF) as *mut c_char;
        let i = vsprintf(buf, fmt, args);
        text(get_current_console(), buf);
        irq_restore(flags);
        i
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn tprintk(fmt: *const c_char, args: ...) -> c_int {
    unsafe {
        let flags = irq_disable();
        let buf = (&raw mut PRINTK_BUF) as *mut c_char;
        let i = vsprintf(buf, fmt, args);
        text(SUPER_CONS, buf);
        irq_restore(flags);
        i
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn printk_r(fmt: *const c_char, args: ...) -> c_int {
    let mut lbuf = [0 as c_char; 512];
    unsafe {
        let flags = irq_disable();
        let i = vsprintf(lbuf.as_mut_ptr(), fmt, args);
        text(get_current_console(), lbuf.as_mut_ptr());
        irq_restore(flags);
        i
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn early_printk(fmt: *const c_char, args: ...) -> c_int {
    unsafe {
        let buf = (&raw mut EARLY_BUF) as *mut c_char;
        let ret = vsprintf(buf, fmt, args);
        if EARLY_PRINTK_CALLED == 0 {
            early_console_init();
            EARLY_PRINTK_CALLED = 1;
        }
        early_print(buf);
        ret
    }
}
