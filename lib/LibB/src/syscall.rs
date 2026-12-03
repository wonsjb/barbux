use core::arch::global_asm;
use core::ffi::{c_char, c_int, c_void};

use crate::c_ulong;

global_asm!(
    r#"
    .text

    .macro SYSCALL0 num, name
    .globl \name
    \name:
        pushl %ebp
        movl %esp, %ebp
        movl $\num, %eax
        int $0x69
        popl %ebp
        ret
    .endm

    .macro SYSCALL1 num, name
    .globl \name
    \name:
        pushl %ebp
        movl %esp, %ebp
        pushl %ebx
        movl $\num, %eax
        movl 8(%ebp), %ebx
        int $0x69
        popl %ebx
        popl %ebp
        ret
    .endm

    .macro SYSCALL2 num, name
    .globl \name
    \name:
        pushl %ebp
        movl %esp, %ebp
        pushl %ecx
        pushl %ebx
        movl $\num, %eax
        movl 8(%ebp), %ebx
        movl 12(%ebp), %ecx
        int $0x69
        popl %ebx
        popl %ecx
        popl %ebp
        ret
    .endm

    .macro SYSCALL3 num, name
    .globl \name
    \name:
        pushl %ebp
        movl %esp, %ebp
        pushl %edx
        pushl %ecx
        pushl %ebx
        movl $\num, %eax
        movl 8(%ebp), %ebx
        movl 12(%ebp), %ecx
        movl 16(%ebp), %edx
        int $0x69
        popl %ebx
        popl %ecx
        popl %edx
        popl %ebp
        ret
    .endm

    .macro SYSCALL4 num, name
    .globl \name
    \name:
        pushl %ebp
        movl %esp, %ebp
        pushl %esi
        pushl %edx
        pushl %ecx
        pushl %ebx
        movl $\num, %eax
        movl 8(%ebp), %ebx
        movl 12(%ebp), %ecx
        movl 16(%ebp), %edx
        movl 20(%ebp), %esi
        int $0x69
        popl %ebx
        popl %ecx
        popl %edx
        popl %esi
        popl %ebp
        ret
    .endm

    SYSCALL1 0, sys_sleep
    SYSCALL1 1, sys_usleep
    SYSCALL1 2, sys_getchar
    SYSCALL1 3, sys_putchar
    SYSCALL1 4, sys_geterreur
    SYSCALL0 5, sys_console_create
    SYSCALL3 6, sys_exec
    SYSCALL1 7, sys_exit
    SYSCALL0 8, sys_getpid
    SYSCALL0 9, sys_getuid
    SYSCALL1 10, sys_setuid
    SYSCALL1 11, sys_addpriority
    SYSCALL4 12, sys_mount
    SYSCALL2 13, sys_open
    SYSCALL3 14, sys_read
    SYSCALL3 15, sys_write
    SYSCALL3 16, sys_seek
    SYSCALL1 17, sys_close
    SYSCALL1 18, sys_pipe
    SYSCALL1 19, sys_page_alloc
    SYSCALL2 20, sys_page_partage
    SYSCALL0 21, sys_gettime
    SYSCALL0 22, sys_uptime
    SYSCALL1 23, sys_P
    SYSCALL1 24, sys_V
    SYSCALL2 25, sys_fcntl
    SYSCALL0 26, sys_file
    SYSCALL0 27, sys_get_free_sem
    SYSCALL1 28, sys_kill
    SYSCALL0 29, sys_getmemalloc
    SYSCALL1 30, sys_getprocesses
    SYSCALL0 31, sys_wait_child
    SYSCALL1 32, sys_page_free
    SYSCALL2 33, sys_setxy
    SYSCALL0 34, sys_getconsole
    SYSCALL1 35, sys_wait
    SYSCALL3 36, sys_netraw
    SYSCALL3 37, sys_ioctl
    SYSCALL2 38, sys_socket
    SYSCALL4 39, sys_addip
    SYSCALL3 40, sys_keymap
    "#,
    options(att_syntax)
);

unsafe extern "C" {
    pub fn sys_sleep(time: c_ulong) -> c_int;
    pub fn sys_usleep(time: c_ulong) -> c_int;
    pub fn sys_getchar(block: c_int) -> c_char;
    pub fn sys_putchar(ch: c_char) -> c_int;
    pub fn sys_geterreur(dest: *mut c_char) -> c_int;
    pub fn sys_console_create() -> c_int;
    pub fn sys_exec(file: *const c_char, console: c_int, block: c_int) -> c_int;
    pub fn sys_exit(ret: c_int) -> c_int;
    pub fn sys_getpid() -> c_int;
    pub fn sys_getuid() -> c_int;
    pub fn sys_setuid(uid: c_int) -> c_int;
    pub fn sys_addpriority(incr: c_int) -> c_int;
    pub fn sys_mount(
        fs: *const c_char,
        device: *const c_char,
        destination: *const c_char,
        options: *const c_char,
    ) -> c_int;
    pub fn sys_open(file: *const c_char, open_type: c_int) -> c_int;
    pub fn sys_read(fd: c_int, dest: *mut c_char, nb: c_int) -> c_int;
    pub fn sys_write(fd: c_int, src: *const c_char, nb: c_int) -> c_int;
    pub fn sys_seek(fd: c_int, deplac: c_int, mode: c_int) -> c_int;
    pub fn sys_close(fd: c_int) -> c_int;
    pub fn sys_pipe(uid: c_int) -> c_int;
    pub fn sys_page_alloc(dest: *mut c_void) -> *mut c_void;
    pub fn sys_page_partage(clef: *mut c_void, dest: *mut c_void) -> *mut c_void;
    pub fn sys_gettime() -> c_int;
    pub fn sys_uptime() -> c_int;
    pub fn sys_P(s: *mut c_void) -> c_int;
    pub fn sys_V(s: *mut c_void) -> c_int;
    pub fn sys_fcntl(fd: c_int, cmd: c_int) -> c_int;
    pub fn sys_file() -> c_int;
    pub fn sys_get_free_sem() -> c_int;
    pub fn sys_kill(pid: c_int) -> c_int;
    pub fn sys_getmemalloc() -> c_int;
    pub fn sys_getprocesses(pi: *mut c_void) -> c_int;
    pub fn sys_wait_child() -> c_int;
    pub fn sys_page_free(dest: *mut c_void) -> c_int;
    pub fn sys_setxy(x: c_int, y: c_int) -> c_int;
    pub fn sys_getconsole() -> c_int;
    pub fn sys_wait(bloc: c_int) -> c_int;
    pub fn sys_netraw(ip: c_int, data: *const c_char, length: c_int) -> c_int;
    pub fn sys_ioctl(fd: c_int, call: c_int, param: *mut c_void) -> c_int;
    pub fn sys_socket(typ: c_int, port: u16) -> c_int;
    pub fn sys_addip(
        namedev: *const c_char,
        nameip: *const c_char,
        id: c_int,
        ip: u32,
    ) -> c_int;
    pub fn sys_keymap(min: *const c_char, maj: *const c_char, altg: *const c_char) -> c_int;
}
