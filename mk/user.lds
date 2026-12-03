OUTPUT_FORMAT("elf32-i386")
OUTPUT_ARCH(i386)
ENTRY(stext)

SECTIONS {
    . = 0x1000000;
    .text : {
        KEEP(*start.o(.text))
        KEEP(*(.text.start))
        *(.text)
        *(.text.*)
    }
    .rodata : {
        *(.rodata)
        *(.rodata.*)
    }
    .data : {
        *(.data)
        *(.data.*)
    }
    __bss_start = .;
    .bss : {
        *(.bss)
        *(.bss.*)
        *(COMMON)
    }
    _end = .;
    /DISCARD/ : {
        *(.comment)
        *(.note)
        *(.note.*)
        *(.eh_frame)
    }
}
