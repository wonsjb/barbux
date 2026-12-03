OUTPUT_FORMAT("elf32-i386", "elf32-i386", "elf32-i386")
OUTPUT_ARCH(i386)

ENTRY(_start)
SECTIONS {

	/* Barbux pg dir */
	. = 0x3000;
	barbux_pg_dir_addr = .;
	
	/* Barbux pg table 0 */
	. = 0x4000;
	barbux_pg_table0_addr = .;
	
	/* Barbux pg map cache */
	. = 0x5000;
	barbux_pg_map_cache = .;

	/* Barbux static bitmap entry */
	. = 0x6000;
	ram_bitmap_entry0_addr = .;

	/* TSS barbux */
	. = 0x10000;
	tss_systeme = .;
	
	
    /* Start address of barbux */
    . = 0x100000;
    stext = . ;
	/* Actual code */
    .text : {
        KEEP(*(.multiboot))
        *(.text.boot)
        *(.text)
        *(.text.*)
        . = ALIGN(16);
    }
	/* Read only data */
    .rodata : {
        . = ALIGN(4);
        *(.rodata)
        *(.rodata.*)
    }
	
	/* Driver initialisation structures */
    . = ALIGN(4);
    .driver.core : {
        core_drivers_beg = . ;
        *(.driver.core);
        core_drivers_end = . ;
    }
    . = ALIGN(4);
    .driver.net : {
        net_drivers_beg = . ;
        *(.driver.net);
        net_drivers_end = . ;
    }
    . = ALIGN(4);
    .driver.char : {
        char_drivers_beg = . ;
        *(.driver.char);
        char_drivers_end = .;
    }
    . = ALIGN(4);
    .driver.block : {
        block_drivers_beg = . ;
        *(.driver.block);
        block_drivers_end = . ;
    }
    . = ALIGN(4);
    .driver.fs : {
        fs_drivers_beg = . ;
        *(.driver.fs);
        fs_drivers_end = . ;
    }
    etext = . ;

    /* Barbux data segment */
    sdata = . ;
    .data : {
        *(.data)
        *(.data.*)
    }
    edata = . ;
    
	/* Barbux Bss */
	. = ALIGN(16);
    sbss = . ;
    .bss : {
        *(.bss)
        *(.bss.*)
        *(COMMON)
    }
    . = ALIGN(16);
    ebss = .;
    ASSERT(ebss <= 0x180000, "Kernel image exceeds 512KB before stack_begin")
	
	/* Various barbux stacks (hacked by rmp, need space for modules) */
	. = 0x180000;
	stack_begin = . ;
	stack_end = stack_begin + 0x2000;
	. = stack_end;
    _pilesys = .;
	pilesys = _pilesys + 0x1000;
	. = pilesys ; 
	piletss = . ;
	piletss_end = piletss + 0x1000;
	. = piletss ;
    
	/* Offset of dynamic ram, after the second meg for the moment */
	. = 0x200000;
	dynam_ram_offset_addr = .;


	/* User process allocation */
	/* This is temporary, will disapear with elf support */
	. = 0x1000000;
	user_text_addr = .;
	. = 0x2000000;
	user_data_addr = .;
	user_const_data_addr = .;
	. = 0x10000000;
	user_stack_addr = .;
	. = 0x11000000;
	user_env_addr = .;

    /DISCARD/ : {
        *(.comment)
        *(.note)
        *(.note.*)
        *(.eh_frame)
    }
}
