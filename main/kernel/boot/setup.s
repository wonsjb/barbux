# 1 "setup.S"
# 1 "<built-in>"
# 1 "<command line>"
# 1 "setup.S"



BARBUXSEG = 0x9020
SMAP = 0x534d4150
MAX_E820_ENTRIES = 32
REALDATASEG = 0x400
start:
jmp _start
chaine:
.ascii "Hum, j'ai un peu plus de place, je vais donc passer en mode protege"
.byte 13,10,0
readsector:
.byte 0x66,0x0,0x0,0x0,0x02,0x2,10,27,0xff,0xfe
dat:
.byte 0,0,0,0,0,0,0
.byte 0,0,0
point:
.byte 46,0
adresse:
.word 0,0

deadloop:
 mov BARBUXSEG,%ax
 mov %ax,%ds
 mov %ax, %es
 mov chaine,%ax
 call print
deadloop2:
 jmp deadloop2

_start:

    mov chaine,%ax
    call print


suite:
    jmp suite
