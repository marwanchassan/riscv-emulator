# first code that runs after reset, the linker puts this at the start of flash
.section .text.start
.globl _start
_start:
    la sp, _stack_top        # stack pointer = top of ram
    call main                # run the c program

    li t0, 0x40000004        # main returned, write to the uart stop register
    li t1, 1
    sw t1, 0(t0)
halt:
    j halt                   # never gets here, emulator stops first