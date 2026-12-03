# Barbux OS

**Barbux** (version `1.0.42`, begun in 2003) is a freestanding 32-bit x86 (`i486`) monolithic hobby operating system. It boots via **GRUB Legacy / Multiboot 1** from a 1.44 MB FAT12 floppy image (`build/barbux.img`), sets up protected-mode segmentation and two-level 4 KB paging, initializes block/character/filesystem/console drivers, mounts the boot floppy via VFAT, and launches user-mode processes (`init`, `login`, `shell`, and utilities).

---

## Table of Contents

- [Quick Start](#quick-start)
- [Repository Layout](#repository-layout)
- [Boot Sequence & Initialization](#boot-sequence--initialization)
- [Memory Architecture](#memory-architecture)
- [Interrupts, Traps & System Call ABI](#interrupts-traps--system-call-abi)
- [Processes, Scheduling & Synchronization](#processes-scheduling--synchronization)
- [Drivers, VFS, Filesystems & Console](#drivers-vfs-filesystems--console)
- [Networking Stack](#networking-stack)
- [Kernel Modules & Debugger (`bkdb`)](#kernel-modules--debugger-bkdb)
- [Userland Runtime & Applications](#userland-runtime--applications)
- [Build System & Configuration](#build-system--configuration)

---

## Quick Start

### Prerequisites

- `gcc` with 32-bit target support (`-m32`, `-march=i486` freestanding)
- GNU `binutils` (`ld`, `objcopy`, `nm`, `strip`, `ar`)
- `make`, `bison`, `flex`
- `mtools` (`mcopy`, `mmd`)
- `qemu-system-i386`

### Build & Run

```bash
# Compile host tools, libraries, userland apps, kernel, and build/barbux.img
make

# Compile (if needed) and boot in QEMU (-cpu 486, 32 MB RAM, NE2000 ISA NIC)
make qemu

# Remove all build outputs (deletes build/)
make clean
```

You can override `QEMU`, `QEMU_FLAGS`, or `BUILD_DIR`:

```bash
make qemu QEMU_FLAGS="-cpu 486 -m 32 -boot a -nographic"
```

### Default Runtime Environment

- **Login credentials** (from [`app/shell/passwd`](app/shell/passwd)):
  - `root` / `eaFm` (UID `0`)
  - `user` / `NaDe` (UID `1`)
- **Keyboard layout**: French AZERTY by default in [`kernel/drivers/clavier.c`](kernel/drivers/clavier.c); keymaps (`qwerty`, `azerty`, `latin1.fr`, `latin1.us`) are packaged on the floppy image and can be switched with `loadkeys` / `keys`.
- **Virtual consoles**: Switch between virtual consoles using `F1`–`F10`.

---

## Repository Layout

All generated build artifacts (`.o`, `.a`, host utilities, bison/flex intermediates, ELFs, flat binaries, `vmbarbux`, `vmbarbux.sym`, and `barbux.img`) are placed out-of-tree under `build/` (ignored by [`.gitignore`](.gitignore)).

```text
.
├── Makefile                # Top-level build, floppy assembly, qemu & bochs targets
├── .gitignore              # Ignores build/
├── mk/                     # Shared Makefile fragments & linker scripts
│   ├── build.mk            # Out-of-tree BUILD_DIR and per-subdir OBJ_DIR resolution
│   ├── bvm.mk              # BVM experimental virtual-memory toggle (BVM=no by default)
│   ├── flags.mk            # Toolchain & freestanding compiler flags
│   ├── vars.mk / kern.vars.mk
│   ├── rules.mk            # Generic .c / .S -> ${OBJ_DIR} compilation rules
│   ├── kern.module.mk      # Relocatable kernel subsystem linking (ld -r)
│   ├── kern.lib.mk         # Kernel static archive rule (ar rcs)
│   ├── clean.mk            # Shared clean rules
│   └── user.lds            # User flat-binary linker script (pins stext at 0x1000000)
├── kernel/                 # Monolithic i486 kernel
│   ├── .config             # Active build config (ARCH=x86_32, FLOPPY=Y, NE2000=Y, BVM=N)
│   ├── config/             # master.config and host config parser (config/src/parse.c)
│   ├── barbux.lds          # Standard kernel linker script (load/run at 0x100000)
│   ├── barbux_bvm.lds      # Experimental higher-half kernel linker script (0xC0000000)
│   ├── kernel/             # Core kernel: main, proc/sched, syscall, exec, bkdb, x86_32/
│   ├── mm/x86_32/          # Physical bitmap (rbmap), paging, kernel/process address spaces
│   ├── drivers/            # VGA video, console, PS/2 kbd, PIC, devfs, floppy, ide/, net/
│   ├── fs/                 # VFS, file descriptors (fichier), fat/ (VFAT), ext2/ (stub)
│   ├── lib/                # Kernel mutexes, vsprintf, vartab, string, memcpy, memset
│   ├── boot/               # Experimental BVM Multiboot stage-1 loader (babo)
│   ├── bvm/                # Experimental Mach/BSD-style pmap stubs (BVM=yes)
│   └── include/            # Kernel headers
├── lib/
│   ├── LibB/               # Native userland C/syscall runtime + bundled bzip2 (bz2/)
│   └── bcurses/            # ncurses-like text UI library used by bed
├── libc/                   # Work-in-progress ANSI/POSIX libc headers & partial sources
├── app/                    # Userland applications
│   ├── init/               # PID 100 init daemon + bison/flex parser for /floppy/etc/init.bs
│   ├── shell/              # login wrapper, Barbux Shell v0.4, passwd file
│   ├── bed/                # Text editor built with bcurses
│   ├── calc/               # Bison/flex expression calculator
│   ├── e2info/             # Ext2 superblock/group descriptor inspector
│   ├── fdisk/              # Partition table / disk utility
│   ├── loadkeys/, loadkeys2/, keymaps/
│   ├── ping/, colors/, compteur/, pagetest/, testjb/, skel/, obs/
│   └── flag
├── utils/                  # Host utilities & boot assets
│   ├── d7                  # 1.44 MB FAT12 floppy template with GRUB Legacy stage1/stage2
│   ├── grub.conf           # GRUB menu.lst (/vmbarbux + /vmbarbux.sym)
│   └── src/mk_bsyms.c      # Converts system.map into SYMS BMOD kernel module
└── doc/                    # Historical French LaTeX/HTML documentation (barbook, lan, switch)
```

---

## Boot Sequence & Initialization

```text
BIOS -> GRUB Legacy (utils/d7, boot/grub/menu.lst)
          │  Loads ELF /vmbarbux @ 0x100000 + Multiboot module /vmbarbux.sym
          ▼
     _start (kernel/kernel/x86_32/head.S)
          │  • Save multiboot magic (%eax) & info ptr (%ebx)
          │  • pic_init(), enable A20 via 8042, reload flat GDT, jump to KERNEL_CS
          │  • Set stack_end (0x182000), init_bss()
          │  • Pagination(mbi): e820_map_init(), rbmap_init(), paging_init(), CR0.PG=1
          │  • early_idt_setup() (traps 0..19)
          ▼
     setup_i386(magic, mbi) (kernel/kernel/x86_32/i386.c)
          │  • Verify MULTIBOOT_BOOTLOADER_MAGIC (0x2BADB002)
          │  • cpu0_init(): cpuid_probe() / do_cpuid() (386/486/Pentium+/AMD)
          │  • mb_parse_cmdline() -> command_line[256]
          │  • mm_init(), traps_init() (IDT vectors 0..14, 16 + int 0x69), init_interrupt() + sti
          ▼
     main() (kernel/kernel/main.c)
          │  • bmodules_init(), kalloc_init(), init_video(), clear(), init_console()
          │  • bmodules_startup() -> mb_load_modules() attaches vmbarbux.sym
          │  • cpus_print(), print_mem_infos(), init_scheduling() (TSS + proc0 + PIT 100 Hz)
          │  • kernel_thread(init_start) -> enters kernel_idle() (hlt + kschedule loop)
          ▼
     init_start() (kernel thread)
          │  • init_clavier() (IRQ1), vfs_init()
          │  • init_all_{core,fs,block,network,char}_drivers()
          │  • Mount VFAT on floppy block device -> /floppy
          │  • fork_exec("/floppy/init", console=0) -> process_exit(current)
          ▼
     Userland (Ring 3 @ 0x01000000)
          └─ /floppy/init parses /floppy/etc/init.bs -> exec("/floppy/login") -> exec("/floppy/shell")
```

---

## Memory Architecture

### Segmentation (`head.S` / [`segments.h`](kernel/include/segments.h))

Barbux uses a flat 4 GB memory model for both kernel and user mode, relying on paging for isolation and privilege separation:

| Selector | Constant | Base / Limit | Privilege / Type |
| --- | --- | --- | --- |
| `0x10` | `KERNEL_CS` | `0x00000000` / 4 GB | Ring 0, Execute/Read |
| `0x18` | `KERNEL_DS` | `0x00000000` / 4 GB | Ring 0, Read/Write |
| `0x23` | `USER_CS` | `0x00000000` / 4 GB | Ring 3, Execute/Read |
| `0x2b` | `USER_DS` | `0x00000000` / 4 GB | Ring 3, Read/Write |
| `0x30` | System TSS | `0x00010000` / `0x67` | 32-bit TSS (`tss_systeme`, holds `esp0`/`ss0`) |

### Physical & Kernel Virtual Layout ([`barbux.lds`](kernel/barbux.lds), [`paging.h`](kernel/include/paging.h))

The first 2 MB of physical RAM (`KERNEL_ID_PAGES = 512` pages up to `DYNAMIC_RAM_OFFSET = 0x200000`) are identity-mapped via `KERNEL_PG_TABLE0` so hardware buffers, VGA memory, kernel code/data, and page tables remain directly addressable in kernel CR3 (`0x3000`).

| Address | Symbol / Define | Purpose |
| --- | --- | --- |
| `0x00003000` | `barbux_pg_dir_addr` / `KERNEL_PG_DIR` | Kernel page directory (4 KB) |
| `0x00004000` | `barbux_pg_table0_addr` / `KERNEL_PG_TABLE0` | Page table 0 (identity maps `0x000000`–`0x200000`) |
| `0x00005000` | `barbux_pg_map_cache` / `KERNEL_PG_MAP_CACHE` | Page table backing the temporary mapping cache |
| `0x00006000` | `ram_bitmap_entry0_addr` / `RAM_BITMAP_ENTRY_0` | Static physical RAM bitmap entry 0 |
| `0x0000FE00` | `alloc_dma_buffer()` | Static 512-byte ISA DMA track buffer (`< 1 MB`) |
| `0x00010000` | `tss_systeme` | x86 System TSS (`esp0` updated on task switch) |
| `0x000B8000` | `VIDEO` | VGA 80×25 text-mode framebuffer |
| `0x00100000` | `stext` .. `ebss` | Kernel `.text`, `.rodata`, `.driver.*`, `.data`, `.bss` |
| `0x00180000` | `stack_begin` .. `stack_end` (`0x182000`) | Bootstrap stack (8 KB) |
| `0x00182000` | `_pilesys` .. `piletss_end` (`0x184000`) | Static system / TSS stacks (4 KB each) |
| `0x00200000` | `dynam_ram_offset_addr` / `DYNAMIC_RAM_OFFSET` | Start of dynamic physical frames managed by `rbmap` |
| `0x20000000` | `HEAP_VIRT_ADDR` | Kernel dynamic heap (`kalloc`, up to `MAX_HEAP_SIZE = 16 MB`) |
| `0xC0000000` | Temporary user-load window | Used by `create_mem_process()` / `kernel_clean()` during `fork_exec()` |
| `0xFA000000` | `PG_MAP_CACHE_ADDR` (`PG_DIR = 1000`) | Virtual window for `page_map_any()` temporary mappings |

### Physical & Virtual Memory Management (`kernel/mm/x86_32/`)

- **Physical frame allocator (`rbmap.c`)**: Parses the Multiboot E820 memory map (`mem.c`) and tracks physical 4 KB frames with 1-byte reference counts (`rbmap_t` = `uint8_t`, supporting up to 4 GB via dynamically mapped index entries beyond `rbmap[0]`).
- **Paging (`pagination.c`, `asm.S`)**: Two-level 4 KB paging (`page_alloc`, `page_free`, `page_map`, `page_map_any`, `page_unmap`, `page_share`, `page_flush`). Note: `mm_init()` conservatively sets `flush_tlb = flush_all_tlb` (reloading `%cr3`) for 386 compatibility, though `flush_one_tlb` (`invlpg`) is implemented in `asm.S`.
- **Kernel heap (`kernel/kernel/kalloc.c`)**: Doubly-linked block allocator (`struct kalloc_header`, 32-byte minimum block, 4-byte aligned, mutex-protected) rooted at `0x20000000`, backed by `page_alloc()` on `KERNEL_PG_DIR`.
- **User address space (`memzone.c`, `memprocess.c`)**: Each user process gets its own page directory (`struct Space` in `memzone.c`), maps `0x000000`–`0x200000` (kernel identity pages), maps its 16 KB kernel stack (`KSTACK_SZ`), and allocates:
  - `user_text_addr` (`0x01000000`): 10 pages (40 KB) for flat binary code, data, and BSS
  - `user_stack_addr` (`0x10000000`): 10 pages (40 KB); initial `ESP = 0x10009FEC`
  - `0x20000000` onward: user heap grown on demand by `LibB`'s `malloc()` via `sys_page_alloc`

> **Experimental `BVM` mode (`BVM=yes`)**: [`kernel/boot/babo.c`](kernel/boot/babo.c), [`kernel/boot/bootstrap.S`](kernel/boot/bootstrap.S), [`kernel/bvm/pmap.c`](kernel/bvm/pmap.c), and [`kernel/barbux_bvm.lds`](kernel/barbux_bvm.lds) contain an unfinished higher-half (`0xC0000000`) Mach/BSD-style `pmap` rewrite where GRUB boots `/babo` with `/vmbarbux` as a Multiboot module. The default config builds with `BVM=no`.

---

## Interrupts, Traps & System Call ABI

### PIC & Hardware Interrupts (`pic.c`, `interrupt.c`, `entry.S`)

The dual i8259A PIC is remapped to IDT vectors `0x20`–`0x2F` (`pic_get_base() == 0x20`):

| IRQ | Vector | Handler | Purpose |
| --- | --- | --- | --- |
| `IRQ0` | `0x20` | `timer_interrupt` ([`scheduler.c`](kernel/kernel/scheduler.c)) | 100 Hz PIT tick (`HZ=100`), `jiffies`, TTL decrement, wakeups |
| `IRQ1` | `0x21` | `do_clavier` ([`clavier.c`](kernel/drivers/clavier.c)) | PS/2 keyboard scancodes, console switch (`F1`–`F10`) |
| `IRQ5` | `0x25` | `network_interrupt` ([`ne2k.c`](kernel/drivers/net/ne2k.c)) | NE2000 ISA NIC RX interrupt |
| `IRQ6` | `0x26` | `floppy_interrupt` ([`floppy.c`](kernel/drivers/floppy.c)) | Floppy disk controller completion (`done = 1`, `wake_up`) |

### CPU Traps ([`traps.c`](kernel/kernel/x86_32/traps.c))

Traps `0`–`14` and `16` are installed by `traps_init()` (`entry.S` macros `ENTRY_FAULT_ZERO` / `ENTRY_FAULT_ERROR`). Faults originating in Ring 3 (`(tf->cs & 3) == 3`, or `tf->code & 0x4` for `#PF`) log the fault and terminate the offending process via `process_exit(current)`; faults in Ring 0 trigger `panic()` and print a `bkdb` stack trace.

### System Call Mechanism (`int $0x69`)

User mode invokes syscalls via software interrupt **`int $0x69`** (installed with `DPL=3` via `set_system_gate(0x69, system_call)`).
In [`lib/LibB/src/syst.h`](lib/LibB/src/syst.h):
- `%eax` holds the syscall number (`0`–`40`).
- Up to 5 arguments are passed in `%ebx`, `%ecx`, `%edx`, `%esi`, `%edi`.
- Inside `system_call` ([`entry.S`](kernel/kernel/x86_32/entry.S)), `SAVE_ALL` pushes registers in reverse order (`%eax`, `%gs`, `%fs`, `%es`, `%ds`, `%ebp`, `%edi`, `%esi`, `%edx`, `%ecx`, `%ebx`), leaving the 5 argument registers directly at the top of the stack in standard `cdecl` order when calling `system_calls[%eax]`.
- The return value is written into `TF_EAX(%esp)` before `syscall_ret` checks `reschedule` and returns via `iret`. Invalid syscall numbers return `-10`.

<details>
<summary>Complete System Call Table (vectors 0–40 in kernel/kernel/x86_32/entry.S)</summary>

| # | Kernel Handler | LibB Wrapper | Description |
| --- | --- | --- | --- |
| `0` | `do_sleep` | `sleep` | Sleep `sec` seconds |
| `1` | `do_usleep` | `usleep` | Sleep `usec` (passed in ticks/ms to `go_to_sleep`) |
| `2` | `do_getchar` | `getchar` | Read character from process console (`block` flag) |
| `3` | `do_putchar` | `putchar` | Write character to process console |
| `4` | `do_geterreur` | `geterreur` | Copy last process error message |
| `5` | `do_console_create` | `console_create` | Allocate a new virtual console |
| `6` | `do_exec` | `exec` | Spawn flat binary from VFS (`file`, `console`, `block`) |
| `7` | `do_exit` | `exit` / `quit` | Terminate current process and notify parent |
| `8` | `do_getpid` | `getpid` | Get current PID |
| `9` | `do_getuid` | `getuid` | Get current UID |
| `10` | `do_setuid` | `setuid` | Set UID (UID 0 required) |
| `11` | `do_addpriority` | `addpriority` | Adjust process priority |
| `12` | `do_mount` | `mount` | Mount filesystem (`fs`, `device`, `destination`, `options`) |
| `13` | `do_open` | `open` | Open VFS path (`file`, `type`) |
| `14` | `do_read` | `read` | Read from open FD (`fd`, `dest`, `nb`) |
| `15` | `do_write` | `write` | Write to open FD (`fd`, `src`, `nb`) |
| `16` | `do_seek` | `seek` | Seek open FD (`fd`, `deplac`, `mode`: 1=beg, 2=cur, 3=end) |
| `17` | `do_close` | `close` | Close open FD |
| `18` | `do_pipe` | `pipe` | Stub (returns `-1`) |
| `19` | `do_page_alloc` | `page_alloc` | Map 4 KB user-accessible page at virtual `dest` |
| `20` | `do_page_partage` | `page_partage` | Unimplemented stub |
| `21` | `do_gettime` | `gettime` | Get uptime seconds (`jiffies / HZ`) |
| `22` | `do_uptime` | `uptime` | Get uptime seconds (`jiffies / HZ`) |
| `23` | `do_P` | `P` | Semaphore wait (`struct semaphore *`) |
| `24` | `do_V` | `V` | Semaphore signal (`struct semaphore *`) |
| `25` | `do_fcntl` | `fcntl` | Toggle `BLOCK_FLAG` on FD |
| `26` | `do_file` | `file` | Stub (returns `0`) |
| `27` | `do_get_free_sem` | `get_free_sem` | Allocate a monotonically increasing semaphore ID |
| `28` | `do_kill` | `kill` | Terminate process `pid` (if UID 0 or matching UID) |
| `29` | `do_get_used_mem` | `getmemalloc` | Return `minfo.used_pages` |
| `30` | `do_get_processes` | `getprocesses` | Count processes or fill `struct procinfo[]` |
| `31` | `do_wait_child` | `wait_child` | Stub (returns `0`) |
| `32` | `do_page_free` | `page_free` | Unmap/free user page at `dest` |
| `33` | `do_setxy` | `setxy` | Move cursor on current console (`0 <= x < 80`, `0 <= y < 25`) |
| `34` | `do_getconsole` | `getconsole` | Return `current->console` |
| `35` | `do_wait` | `wait` | Wait for child exit status (`bloc` 0 or 1) |
| `36` | `do_rawip` | `netraw` | Raw IP stub (UID 0) |
| `37` | `do_ioctl` | `ioctl` | Device/console ioctl on FD |
| `38` | `do_socket` | `socket` | Open network socket (`UDP`, `TCP_CLIENT`, `TCP_SERVEUR`) |
| `39` | `do_addip` | `add_ip` | Bind IP address to Ethernet interface |
| `40` | `do_keymap` | `keymap` | Replace kernel scancode tables (`min`, `maj`, `altg`) |

</details>

---

## Processes, Scheduling & Synchronization

- **Process descriptor (`struct process` in [`process.h`](kernel/include/process.h))**: Doubly-linked circular list anchored at `proc0` (PID `0`, swapper/idle). Kernel threads receive PIDs `1`–`99`; user processes receive PIDs `>= 100`. Each process owns a 16 KB kernel stack (`KSTACK_SZ = 0x4000`), up to `NB_FICHIER` (`10`) open file descriptors (`stdin`/`stdout`/`stderr` pre-opened on console via `create_fichier()`), and a `struct Space *` page directory.
- **Process states**: `RUNNING` (`0`), `STOPPED` (`1`), `SLEEPING` (`2`), `UNINTERRUPTIBLE` (`3`), `MORT` (`4`).
- **Preemptive priority/TTL scheduler ([`scheduler.c`](kernel/kernel/scheduler.c))**:
  - `timer_interrupt` runs at `100 Hz`, decrements `current->ttl`, checks sleeping timeouts (`update_timeouts()`), and sets `reschedule = 1` when `current->ttl <= 0`.
  - When returning to Ring 3 (`syscall_ret`) or voluntarily yielding in kernel mode (`kschedule()`), `do_schedule()` calls `schedule()` to pick the next `RUNNING` process with `ttl > 0` (replenishing `p->ttl = p->priority` across processes when needed; falling back to `proc0` if none are runnable).
  - `switch_task()` ([`entry.S`](kernel/kernel/x86_32/entry.S)) saves `%esp` into `PROC_CTX_ESP`, switches `%esp` to the next process's kernel stack, updates `current`, updates `tss_systeme.esp0`, and resumes through `schedule_finish()` (which restores the target `%cr3` and executes `do_iret`).
- **Synchronization**:
  - Kernel mutexes ([`kernel/lib/mutex.c`](kernel/lib/mutex.c)): `mutex_init`, `mutex_lock`, `mutex_unlock`, `mutex_wait`, `mutex_try_lock` backed by per-mutex wait queues using `go_to_sleep(0)` / `wake_up()`.
  - Interrupt-critical helpers: `irq_disable()` / `irq_restore()`.

---

## Drivers, VFS, Filesystems & Console

### Linker-Section Driver Discovery

Subsystem drivers declare descriptors using linker section attributes (`__driver_core`, `__driver_fs`, `__driver_block`, `__driver_net`, `__driver_char`), which [`barbux.lds`](kernel/barbux.lds) gathers into contiguous `.driver.*` sections bounded by `*_drivers_beg` and `*_drivers_end`. At boot, `init_start()` iterates through each section in dependency order (`core` uses a dependency relaxation loop in [`core.c`](kernel/kernel/core.c)).

### VFS & Filesystems (`kernel/fs/`)

- **VFS ([`vfs.c`](kernel/fs/vfs.c), [`fichier.c`](kernel/fs/fichier.c))**: Tree of `struct vfs_rep` mount nodes (`vfs_mount`, `vfs_umount`, `vfs_open`, `vfs_stat`, `vfs_unlink`) dispatching to per-mount filesystem callbacks and per-FD `struct fichier` function pointers (`read`, `write`, `close`, `ioctl`).
- **VFAT ([`kernel/fs/fat/vfat.c`](kernel/fs/fat/vfat.c))**: Adapted from GRUB's FAT driver; supports FAT12, FAT16, FAT32, and VFAT long filenames (`LFN`). Used to mount the boot floppy at `/floppy`.
- **DevFS ([`kernel/drivers/devfs.c`](kernel/drivers/devfs.c))**: Virtual device filesystem exposing registered block and char devices (e.g., `fd0`, `hdc`) and mountable at `/devfs`.
- **Ext2 ([`kernel/fs/ext2/ext2fs.c`](kernel/fs/ext2/ext2fs.c))**: Minimal placeholder (`ext2_mount` stub).

### Block, Video & Input Drivers (`kernel/drivers/`)

- **Floppy (`floppy.c`)**: NEC765 / enhanced FDC driver using ISA DMA channel 2 (buffer at `0xFE00`), `IRQ6` completion wakeups (`waitfdc`), and automatic 1.44 MB / 1.68 MB geometry probing (`fd0`).
- **IDE / ATA (`drivers/ide/hd.c`)**: Probes `ide0`/`ide1` primary/secondary channels for ATA hard disks, MBR partition tables, and ATAPI CD-ROMs (e.g., `hdc`).
- **VGA Text Console (`video.c`, `console.c`)**: Supports 80×25 color text mode (`0xB8000`) and dynamic virtual consoles (`F1`–`F10` switching, per-console screen buffers, colors, cursor tracking, echo/noecho `ioctl`, and scroll control).
- **PS/2 Keyboard (`clavier.c`)**: `IRQ1` scancode translator with runtime-loadable `min`/`maj`/`altg` keymap tables (`sys_keymap`).

---

## Networking Stack

Located under [`kernel/drivers/net/`](kernel/drivers/net/):

- **NIC & Loopback**: ISA NE2000 driver ([`ne2k.c`](kernel/drivers/net/ne2k.c), hardcoded in `netcore.c` at `iobase = 0x220`, `irq = 5`) and software loopback ([`lo.c`](kernel/drivers/net/lo.c)).
- **Protocols**: Ethernet dispatch (`netcore.c`), ARP cache & resolution (`arp.c`), IPv4 (`ip.c`), ICMP (`icmp.c`), UDP (`udp.c`), TCP (`tcp.c`), and BSD-like socket FD adapters (`socket.c`, `sys_socket`, `sys_addip`).
- *Note*: `init_net()` in [`netcore.c`](kernel/drivers/net/netcore.c) is implemented, though [`netcore.c`](kernel/drivers/net/netcore.c) does not currently register a `struct network_driver` with `__driver_net`, so `init.bs` logs `ip.c : device ne2k not found` / `device lo not found` on boot.

---

## Kernel Modules & Debugger (`bkdb`)

- **Multiboot modules ([`module.c`](kernel/kernel/module.c))**: `bmodules_init()` registers handlers and `mb_load_modules()` probes Multiboot modules carrying a validated `BMOD` header (`BMODULE_MAGIC = 0x444f4d42`, 32-bit checksum).
- **Symbol table (`SYMS`, [`syms.c`](kernel/kernel/syms.c))**: [`utils/src/mk_bsyms.c`](utils/src/mk_bsyms.c) packs sorted kernel symbols from `system.map` (`stext` through `ebss`) into `build/vmbarbux.sym` (`BM_SYMTABLE_MAGIC = 0x534d5953`), loaded by GRUB as `/vmbarbux.sym`.
- **Kernel debugger ([`bkdb.c`](kernel/kernel/bkdb.c))**: `print_call_trace()` walks `%ebp` frames up to `MAX_TRACE_LEN = 32`, resolves symbol offsets via `vmbarbux.sym`, and decodes `<IRQ N>`, `<Trap N>`, and `<System call N>` boundaries across `trap_frame` records.

---

## Userland Runtime & Applications

### Userland Libraries

- **`LibB` (`lib/LibB/`)**: Native userland library implementing `int $0x69` wrappers (`syst.S`/`syst.h`), process/file/console/network helpers, `printf`/`vsprintf`, `malloc`/`free`/`realloc` (page-backed at `0x20000000` via `page_alloc`), and bundled `libbz2` (`src/bz2/`).
- **`bcurses` (`lib/bcurses/`)**: Lightweight curses-compatible window/color/input library targeting Barbux consoles.
- **`libc/`**: Unintegrated ANSI/POSIX header and source skeleton (`libc/Makefile` is not wired into the top-level build).

### Applications (`app/`)

All user binaries are linked with [`mk/user.lds`](mk/user.lds) (guaranteeing `start.o`'s `stext` sits at byte `0` / `0x01000000`) and stripped to flat raw binaries via `objcopy -O binary`.

| Binary on Floppy | Source | Description |
| --- | --- | --- |
| `/init` | [`app/init/`](app/init) | Parses `/floppy/etc/init.bs` via bison/flex; configures network interfaces, mounts `/devfs`, creates consoles, and runs `/floppy/login` |
| `/login` | [`app/shell/login.c`](app/shell/login.c) | Respawns `/floppy/shell` on the current console |
| `/shell` | [`app/shell/shell.c`](app/shell/shell.c) | **Barbux Shell v0.4**: authenticates against `/floppy/passwd` and provides built-ins `ls`, `cd`, `cat`, `wd`, `touch`, `append`, `ps`, `mem`, `exec`, `kill`, `open`, `read`, `getti`, `upti`, `cls`, `hello`, `exit` |
| `/bed` | [`app/bed/`](app/bed) | Full-screen `bcurses` text editor |
| `/calc` | [`app/calc/`](app/calc) | Bison/flex arithmetic calculator |
| `/e2info` | [`app/e2info/`](app/e2info) | Ext2 superblock and group descriptor reader |
| `/fdisk` | [`app/fdisk/`](app/fdisk) | Disk / MBR partition utility |
| `/loadkeys`, `/keys` | [`app/loadkeys/`](app/loadkeys), [`app/loadkeys2/`](app/loadkeys2) | Runtime keymap loaders (`qwerty`, `azerty`, `latin1.fr`, `latin1.us`) |
| `/ping` | [`app/ping/`](app/ping) | Network test client |
| `/color`, `/compteur`, `/testjb` | [`app/colors/`](app/colors), [`app/compteur/`](app/compteur), [`app/testjb/`](app/testjb) | Console color, counter, and UDP test programs |

---

## Build System & Configuration

- **Out-of-tree build (`mk/build.mk`)**: Every Makefile derives `OBJ_DIR = ${BUILD_DIR}/<subdir>` so `make` never writes `.o`, `.a`, ELFs, or generated parser files into the source tree.
- **Kernel configuration ([`kernel/.config`](kernel/.config), [`kernel/config/master.config`](kernel/config/master.config))**: Host tool `build/kernel/config/src/parse` compiles `.config` + `master.config` into `build/kernel/config/Makefile.conf`, setting `ARCH_CFLAGS` (`-m32 -march=i486 -fno-pie -fno-pic -fno-stack-protector -fcf-protection=none -fno-asynchronous-unwind-tables -fcommon`), `ARCH_LDFLAGS` (`-m elf_i386`), and optional `DRIVER_LIST`.
- **Floppy image assembly**: The top-level `Makefile` copies the pre-formatted GRUB Legacy FAT12 image [`utils/d7`](utils/d7) to `build/d7`, populates `/vmbarbux`, `/vmbarbux.sym`, `/boot/grub/menu.lst`, user binaries, `/etc/init.bs`, `/passwd`, and keymaps with `mtools`, and outputs `build/barbux.img`.
