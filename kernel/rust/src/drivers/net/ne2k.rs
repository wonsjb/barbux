use core::ffi::{c_int, c_uint, c_void};
use core::ptr;

use crate::arch::x86_32::interrupt::register_irq;
use crate::arch::x86_32::{inb, inb_p, insw, inw, outb, outb_p, outsw};
use crate::drivers::console::printk;
use crate::drivers::net::netcore::{decode_paquet, get_net_buffer};
use crate::drivers::pic::pic_ack_interrupt;
use crate::ffi::{AdresseMac, EthDev, TrapFrame};
use crate::scheduler::jiffies;

const NE_CMD: u16 = 0x00;
const NE_DATAPORT: u16 = 0x10;
const NE_RESET: u16 = 0x1f;

const E8390_RXCONFIG: u8 = 0x04;
const E8390_TXCONFIG: u8 = 0x00;

const E8390_STOP: u8 = 0x01;
const E8390_START: u8 = 0x02;
const E8390_TRANS: u8 = 0x04;
const E8390_RREAD: u8 = 0x08;
const E8390_RWRITE: u8 = 0x10;
const E8390_NODMA: u8 = 0x20;
const E8390_PAGE0: u8 = 0x00;
const E8390_PAGE1: u8 = 0x40;

const E8390_CMD: u16 = 0x00;
const EN0_STARTPG: u16 = 0x01;
const EN0_STOPPG: u16 = 0x02;
const EN0_BOUNDARY: u16 = 0x03;
const EN0_TPSR: u16 = 0x04;
const EN0_TCNTLO: u16 = 0x05;
const EN0_TCNTHI: u16 = 0x06;
const EN0_ISR: u16 = 0x07;
const EN0_RSARLO: u16 = 0x08;
const EN0_RSARHI: u16 = 0x09;
const EN0_RCNTLO: u16 = 0x0a;
const EN0_RCNTHI: u16 = 0x0b;
const EN0_RXCR: u16 = 0x0c;
const EN0_TXCR: u16 = 0x0d;
const EN0_COUNTER0: u16 = 0x0d;
const EN0_DCFG: u16 = 0x0e;
const EN0_IMR: u16 = 0x0f;

const ENISR_RDC: u8 = 0x40;
const ENISR_RESET: u8 = 0x80;

const EN1_CURPAG: u16 = 0x07;

#[unsafe(no_mangle)]
pub static mut SA_prom: [i16; 32] = [0; 32];

#[unsafe(no_mangle)]
pub static mut mac: [u8; 6] = [0; 6];

static mut DEV_IRQ: *mut EthDev = ptr::null_mut();
static mut OLD_CURR_PAGE: c_int = 0x50;

#[unsafe(no_mangle)]
pub unsafe extern "C" fn ne2k_pci_reset_8390(base: crate::ffi::c_long) {
    unsafe {
        let base_port = base as u16;
        let reset_start_time = ptr::read_volatile(&raw const jiffies);

        printk(c"net0: Resetting the 8390 t=%ld...\n".as_ptr(), reset_start_time);

        let v = inb(base_port + NE_RESET);
        outb(v, base_port + NE_RESET);

        while (inb(base_port + EN0_ISR) & ENISR_RESET) == 0 {
            let now = ptr::read_volatile(&raw const jiffies);
            if now.wrapping_sub(reset_start_time) > 2 {
                printk(
                    c"%s: ne2k_pci_reset_8390() did not complete.\n".as_ptr(),
                    c"net0 *".as_ptr(),
                );
                break;
            }
        }
        outb(ENISR_RESET, base_port + EN0_ISR);
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn init_ne2k(dev: *mut EthDev) {
    unsafe {
        let ioaddr = (*dev).iobase as u16;
        let irq = (*dev).irq as c_uint;

        let reg0 = inb(ioaddr);
        outb(E8390_NODMA + E8390_PAGE1 + E8390_STOP, ioaddr + E8390_CMD);
        let regd = inb(ioaddr + 0x0d);
        outb(0xff, ioaddr + 0x0d);
        outb(E8390_NODMA + E8390_PAGE0, ioaddr + E8390_CMD);
        let _ = inb(ioaddr + EN0_COUNTER0);
        if inb(ioaddr + EN0_COUNTER0) != 0 {
            outb(reg0, ioaddr);
            outb(regd, ioaddr + 0x0d);
            printk(
                c"verification 8390 echouee -- %d %d\n".as_ptr(),
                regd as c_int,
                reg0 as c_int,
            );
        }

        let reset_start_time = ptr::read_volatile(&raw const jiffies);
        let rv = inb(ioaddr + NE_RESET);
        outb(rv, ioaddr + NE_RESET);

        while (inb(ioaddr + EN0_ISR) & ENISR_RESET) == 0 {
            let now = ptr::read_volatile(&raw const jiffies);
            if now.wrapping_sub(reset_start_time) > 2 {
                printk(c"Card failure (no reset ack).\n".as_ptr());
                break;
            }
        }
        outb(0xff, ioaddr + EN0_ISR);

        let program_seq: [(u8, u16); 13] = [
            (E8390_NODMA + E8390_PAGE0 + E8390_STOP, E8390_CMD),
            (0x49, EN0_DCFG),
            (0x00, EN0_RCNTLO),
            (0x00, EN0_RCNTHI),
            (0x00, EN0_IMR),
            (0xff, EN0_ISR),
            (E8390_RXCONFIG, EN0_RXCR),
            (E8390_TXCONFIG, EN0_TXCR),
            (32, EN0_RCNTLO),
            (0x00, EN0_RCNTHI),
            (0x00, EN0_RSARLO),
            (0x00, EN0_RSARHI),
            (E8390_RREAD + E8390_START, E8390_CMD),
        ];
        for &(val, off) in &program_seq {
            outb(val, ioaddr + off);
        }

        let mut i = 0;
        while i < 16 {
            SA_prom[i] = inw(ioaddr + NE_DATAPORT) as i16;
            i += 1;
        }
        let prom_bytes = (&raw const SA_prom) as *const u8;
        i = 0;
        while i < 6 {
            mac[i] = *prom_bytes.add(i << 1);
            i += 1;
        }

        outb(0x49, ioaddr + EN0_DCFG);
        outb(E8390_NODMA + E8390_PAGE1 + E8390_STOP, ioaddr + E8390_CMD);
        outb(0x50, ioaddr + EN1_CURPAG);

        i = 0;
        while i < 6 {
            outb(mac[i], ioaddr + 1 + (i as u16));
            i += 1;
        }

        outb(E8390_NODMA + E8390_PAGE0 + E8390_STOP, ioaddr + E8390_CMD);
        outb(0x50, ioaddr + EN0_STARTPG);
        outb(0xa0, ioaddr + EN0_STOPPG);
        outb(0xa0, ioaddr + EN0_BOUNDARY);

        DEV_IRQ = dev;
        register_irq(irq, Some(network_interrupt));
        outb(1, ioaddr + EN0_IMR);
        outb_p(0xff, ioaddr + EN0_ISR);

        let mymac = AdresseMac {
            a0: mac[0],
            a1: mac[1],
            a2: mac[2],
            a3: mac[3],
            a4: mac[4],
            a5: mac[5],
        };
        (*dev).mac = mymac;
        (*dev).start_page = 0x40;
        (*dev).write = Some(ne2k_pci_block_output);

        let dummy = b"ceci est un paquet debile contenant au moins 42 octets\0";
        ne2k_pci_block_output(dev, 42, dummy.as_ptr());

        printk(
            c"Carte Ne2k initialisée\nAdresse mac : %x:%x:%x:%x:%x:%x\n".as_ptr(),
            mac[0] as c_int,
            mac[1] as c_int,
            mac[2] as c_int,
            mac[3] as c_int,
            mac[4] as c_int,
            mac[5] as c_int,
        );
    }
}

unsafe extern "C" fn ne2k_pci_block_output(
    dev: *mut EthDev,
    mut count: c_int,
    buf: *const u8,
) -> c_int {
    unsafe {
        let nic_base = (*dev).iobase as u16;
        let start_page = (*dev).start_page;

        if (count & 0x01) != 0 {
            count += 1;
        }

        outb(E8390_PAGE0 + E8390_START + E8390_NODMA, nic_base + NE_CMD);
        outb(ENISR_RDC, nic_base + EN0_ISR);

        outb((count & 0xff) as u8, nic_base + EN0_RCNTLO);
        outb(((count >> 8) & 0xff) as u8, nic_base + EN0_RCNTHI);
        outb(0x00, nic_base + EN0_RSARLO);
        outb(start_page as u8, nic_base + EN0_RSARHI);
        outb(E8390_RWRITE + E8390_START, nic_base + NE_CMD);

        outsw(
            nic_base + NE_DATAPORT,
            buf as *const c_void,
            (count >> 1) as u32,
        );

        let dma_start = ptr::read_volatile(&raw const jiffies);
        while (inb(nic_base + EN0_ISR) & ENISR_RDC) == 0 {
            printk(c"%d\n".as_ptr(), 0 as c_int);
            let now = ptr::read_volatile(&raw const jiffies);
            if now.wrapping_sub(dma_start) > 2 {
                printk(c"net0: timeout waiting for Tx RDC.\n".as_ptr());
                break;
            }
        }

        outb(ENISR_RDC, nic_base + EN0_ISR);
        ns8390_trigger_send(nic_base, count as u32, 0x40);
    }
    0
}

unsafe fn ns8390_trigger_send(e8390_base: u16, length: u32, start_page: u8) {
    unsafe {
        outb_p(E8390_NODMA + E8390_PAGE0, e8390_base + E8390_CMD);
        if (inb_p(e8390_base) & E8390_TRANS) != 0 {
            printk(c"net 0: trigger_send() called with the transmitter busy.\n".as_ptr());
            return;
        }
        outb_p((length & 0xff) as u8, e8390_base + EN0_TCNTLO);
        outb_p(((length >> 8) & 0xff) as u8, e8390_base + EN0_TCNTHI);
        outb_p(start_page, e8390_base + EN0_TPSR);
        outb_p(
            E8390_NODMA + E8390_TRANS + E8390_START,
            e8390_base + E8390_CMD,
        );
    }
}

unsafe fn ne2k_pci_block_input(
    dev: *mut EthDev,
    count: c_int,
    buf: *mut u8,
    ring_offset: c_int,
) {
    if count == 0 {
        return;
    }
    unsafe {
        let nic_base = (*dev).iobase as u16;
        outb(E8390_NODMA + E8390_PAGE0 + E8390_START, nic_base + NE_CMD);
        outb((count & 0xff) as u8, nic_base + EN0_RCNTLO);
        outb(((count >> 8) & 0xff) as u8, nic_base + EN0_RCNTHI);
        outb((ring_offset & 0xff) as u8, nic_base + EN0_RSARLO);
        outb(((ring_offset >> 8) & 0xff) as u8, nic_base + EN0_RSARHI);
        outb(E8390_RREAD + E8390_START, nic_base + NE_CMD);

        insw(
            nic_base + NE_DATAPORT,
            buf as *mut c_void,
            (count >> 1) as u32,
        );
        if (count & 0x01) != 0 {
            *buf.add((count - 1) as usize) = inb(nic_base + NE_DATAPORT);
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn network_interrupt(interrupt: c_uint, _tf: *mut TrapFrame) {
    unsafe {
        let dev = DEV_IRQ;
        let ioaddr = (*dev).iobase as u16;

        outb(E8390_NODMA + E8390_PAGE1 + E8390_STOP, ioaddr + E8390_CMD);
        let curr_page = inb(ioaddr + EN1_CURPAG) as c_int;
        outb(E8390_NODMA + E8390_PAGE0 + E8390_STOP, ioaddr + E8390_CMD);
        outb(curr_page as u8, ioaddr + EN0_BOUNDARY);

        if curr_page == OLD_CURR_PAGE || !(0x50..0xa0).contains(&curr_page) {
            outb_p(0xff, ioaddr + EN0_ISR);
            pic_ack_interrupt(interrupt);
            return;
        }

        let (taille, coupe) = if curr_page > OLD_CURR_PAGE {
            (curr_page - OLD_CURR_PAGE, false)
        } else {
            (0xa0 - 0x50 - (OLD_CURR_PAGE - curr_page), true)
        };

        if taille <= 0 || taille * 256 > 0x10000 {
            OLD_CURR_PAGE = curr_page;
            outb_p(0xff, ioaddr + EN0_ISR);
            pic_ack_interrupt(interrupt);
            return;
        }

        let buf = get_net_buffer();
        if !coupe {
            ne2k_pci_block_input(dev, taille * 256, buf, OLD_CURR_PAGE * 256);
        } else {
            let first = (0xa0 - OLD_CURR_PAGE) * 256;
            ne2k_pci_block_input(dev, first, buf, OLD_CURR_PAGE * 256);
            ne2k_pci_block_input(
                dev,
                (curr_page - 0x50) * 256,
                buf.add(first as usize),
                0x50 * 256,
            );
        }

        decode_paquet(dev, buf, taille * 256);

        OLD_CURR_PAGE = curr_page;
        outb_p(0xff, ioaddr + EN0_ISR);
        pic_ack_interrupt(interrupt);
    }
}
