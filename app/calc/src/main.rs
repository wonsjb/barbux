#![no_std]
#![no_main]

use core::ffi::c_char;

use barbux_libb::console::{getchar, putchar};
use barbux_libb::print;
use barbux_libb::println;

mod parser;

use parser::{eval_line, CalcErr};

barbux_libb::entry!(main);

fn read_line(buf: &mut [u8; 256]) -> usize {
    let mut pos = 0usize;
    loop {
        let ch = unsafe { getchar(1) } as u8;
        match ch {
            b'\n' | b'\r' => {
                unsafe {
                    putchar(b'\n' as c_char);
                }
                return pos;
            }
            127 => {
                if pos > 0 {
                    unsafe {
                        putchar(127);
                    }
                    pos -= 1;
                }
            }
            c if c >= b' ' => {
                if pos < buf.len() {
                    buf[pos] = c;
                    pos += 1;
                    unsafe {
                        putchar(c as c_char);
                    }
                }
            }
            _ => {}
        }
    }
}

fn main() -> i32 {
    println!("Calculatrice - Barbux\nEntrer un calcul (q pour quitter) :");

    let mut buf = [0u8; 256];
    loop {
        print!("> ");
        let n = read_line(&mut buf);
        let trimmed = buf[..n].trim_ascii();
        if trimmed.is_empty() {
            continue;
        }
        if matches!(trimmed, b"q" | b"quit" | b"exit") {
            return 0;
        }
        match eval_line(trimmed) {
            Ok(v) => println!("Resultat : {}", v),
            Err(CalcErr::DivZero) => println!("Division par zero"),
            Err(CalcErr::NegExp) => println!("Exposant negatif"),
            Err(CalcErr::Syntax) => println!("Erreur de syntaxe"),
        }
    }
}
