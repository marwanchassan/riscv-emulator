ENTRY(_start)

MEMORY {
    FLASH (rx) : ORIGIN = 0x08000000, LENGTH = 64K
    RAM (rw)   : ORIGIN = 0x20000000, LENGTH = 64K
}

SECTIONS {
    .text : {
        *(.text.start)       /* startup code first, so it is the entry point */
        *(.text*)
    } > FLASH

    .rodata : { *(.rodata*) } > FLASH

    .data : { *(.data*) } > RAM
    .bss : { *(.bss*) *(COMMON) } > RAM

    _stack_top = ORIGIN(RAM) + LENGTH(RAM);
}