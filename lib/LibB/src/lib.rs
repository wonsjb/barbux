#![no_std]
#![allow(non_camel_case_types)]
#![allow(non_upper_case_globals)]
#![allow(non_snake_case)]
#![allow(dead_code)]

pub type c_long = i32;
pub type c_ulong = u32;

pub mod console;
pub mod crypt;
pub mod error;
pub mod fichier;
pub mod file;
pub mod malloc;
pub mod mem;
pub mod misc;
pub mod net;
pub mod process;
pub mod stdlib;
pub mod string;
pub mod syscall;
pub mod vsprintf;

#[panic_handler]
fn panic(_info: &core::panic::PanicInfo) -> ! {
    unsafe {
        syscall::sys_exit(1);
    }
    loop {}
}

#[macro_export]
macro_rules! entry {
    ($main_fn:path) => {
        #[unsafe(no_mangle)]
        #[unsafe(link_section = ".text.start")]
        pub extern "C" fn stext() -> ! {
            let rc: i32 = $main_fn();
            unsafe {
                $crate::process::exit(rc);
            }
            loop {}
        }
    };
}

#[macro_export]
macro_rules! print {
    ($($arg:tt)*) => {{
        use core::fmt::Write as _;
        let _ = core::write!($crate::console::ConsoleWriter, $($arg)*);
    }};
}

#[macro_export]
macro_rules! println {
    () => {
        $crate::print!("\n")
    };
    ($($arg:tt)*) => {{
        use core::fmt::Write as _;
        let _ = core::writeln!($crate::console::ConsoleWriter, $($arg)*);
    }};
}
