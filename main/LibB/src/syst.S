#include "syst.h"


.global	sys_putchar
.global sys_getchar
.global sys_console_create
.global sys_mount
.global sys_open
.global sys_read
.global sys_write
.global sys_seek
.global sys_close
.global sys_pipe
.global sys_page_alloc
.global sys_page_partage
.global sys_gettime
.global sys_uptime
.global sys_exec
.global sys_exit
.global sys_kill
.global sys_sleep
.global sys_usleep
.global sys_geterreur
.global sys_getpid
.global sys_getuid
.global sys_setuid
.global sys_addpriority
.global sys_P
.global sys_V
.global sys_fcntl
.global sys_file
.global sys_get_free_sem
.global sys_getmemalloc
.global sys_getprocesses
.global sys_wait_child
.global sys_page_free
.global sys_setxy
.global sys_getconsole
.global sys_wait
.global sys_netraw
.global sys_ioctl
.global sys_socket
.global sys_addip
.global sys_keymap

			
	SYSCALL(0, sys_sleep, 1)
	SYSCALL(1, sys_usleep, 1)
	SYSCALL(2, sys_getchar, 1)
	SYSCALL(3, sys_putchar, 1)
	SYSCALL(4, sys_geterreur, 1)
	SYSCALL(5, sys_console_create, 0)
	SYSCALL(6, sys_exec, 3)
	SYSCALL(7, sys_exit, 1)
	SYSCALL(8, sys_getpid, 0)
	SYSCALL(9, sys_getuid, 0)
	SYSCALL(10, sys_setuid, 1)
	SYSCALL(11, sys_addpriority, 1)
	SYSCALL(12, sys_mount, 1)
	SYSCALL(13, sys_open, 2)
	SYSCALL(14, sys_read, 3)
	SYSCALL(15, sys_write, 3)
	SYSCALL(16, sys_seek, 3)
	SYSCALL(17, sys_close, 1)
	SYSCALL(18, sys_pipe, 1)
	SYSCALL(19, sys_page_alloc, 1)
	SYSCALL(20, sys_page_partage, 2)
	SYSCALL(21, sys_gettime, 0)
	SYSCALL(22, sys_uptime, 0)
	SYSCALL(23, sys_P, 1)
	SYSCALL(24, sys_V, 1)
	SYSCALL(25, sys_fcntl, 2)
	SYSCALL(26, sys_file, 0)
	SYSCALL(27, sys_get_free_sem, 0)
	SYSCALL(28, sys_kill, 1)
	SYSCALL(29, sys_getmemalloc, 0)
	SYSCALL(30, sys_getprocesses, 1)
	SYSCALL(31, sys_wait_child, 0)
	SYSCALL(32, sys_page_free, 1)
	SYSCALL(33, sys_setxy, 2)
	SYSCALL(34, sys_getconsole, 0)
	SYSCALL(35, sys_wait, 1)
	SYSCALL(36, sys_netraw, 3)
	SYSCALL(37, sys_ioctl, 3)
	SYSCALL(38, sys_socket, 2)
	SYSCALL(39, sys_addip, 4)
        SYSCALL(40, sys_keymap, 3)
	
