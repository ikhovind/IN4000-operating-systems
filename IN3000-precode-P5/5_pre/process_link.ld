ENTRY(_start)

SECTIONS {
    /* Link .text section at 0x1000000 */
    .text 0x1000000 : {
        /* Start with the .text section of proc_start.o */
        proc_start.o(.text);

        /* Continue with the .text section of other files */
        *(.text);

    }

    /* data section */
    .data : { *(.data) }

    /* bss section */
    .bss :  { *(.bss)  *(COMMON) }
}

