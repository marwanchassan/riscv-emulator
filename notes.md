from a video: a computer has at least one CPU, a CPU (fetch, decode, execute) a continuous stream of instructions called a program. program instructions are then expressed in machine language, each machine language instruction is binary value. to simplify these machine language programs, we use a set of mnemonics called an assmembly language

RV32I (32-bit general purpose) (I stands for integer, E stands for embedded)
    - contains 40 unique instructions
    - there seems to be 32 registers that are each 32 bits wide
        - x0 is hardwired as all 0s
        - x1 - x31 are general purpose registers
        - pc is program counter, holds address of next instruction
        - any x register can be used for anything but commonly
            - x1 holds return address for a call
            - x2 as stack pointer
            - x5 available as an alternate link register


    - like cores in other CPUs, a hart (hardware thread) in a RISC V CPU refers to a collection of 32 registers, more than 1 hart means CPU can run more than 1 program at a time

    - a peripheral is a device that is not a CPU or RAM, used to transfer data in/out of RAM

what we're creating:
    1. write small C program for the firmware
    2. a cross compiler (runs on my mac but produces RISC-V output) turns it into machine code, which is the raw instruction bits
    3. C++ emulator loads that file into memory, it only ever sees the bits, not the C code
    4. CPU class runs the loop: fetch the instruction at the program counter, decode it, execute it, repeat

    ELF (executable and linkable format) is the binary file format for executable programs
        - header says what architecture the code is for, whether its 32/64 bit, which byte order it uses, and the entry point (the address where execution should start)
        - segment information says "put these bytes at this address"
        - sections holds the code, initalized data, symbol names, debug info, etc. 

        so im assuming this elf file is the file that gets created during the compile phase, and we need to compile our C program into RISC V machine instructions specifically but also in our code, we need to ignore an elf file that's not RISC V instructions 

        we need to parse through the ELF file: read the header, find the loadable pieces, copy each to its address, set the program counter to the entry point. 


    startup file
        - first thing that runs after reset, before main(). 
        - sets up the stack, copies initialized variables from flash into RAM, zeroes the uninitialized ones, then calls main()
        - provides the vector table, a list of addresses at a fixed spot (the interrupt and reset handlers, so the CPU knows where to jump)

    linker script (.ld file)
        - decribes the chips memory: "flash starts here and is this big, RAM starts there and is this big"
        - tells the linker which part of your program go in which region, which is how the compiler's output gets the correct addresses


    1. the linker script says where the chip's memory is 
    2. the compiler and linker place your code in flash and variables in RAM. the .map file is their report of where everything loaded, and .elf is the result
    3. at reset, the CPU looks at the start of flash for two things: the starting stack pointer, and the address of the reset handler, then jumps there which is the startup code.
    4. the startup code sets up RAM, then calls the system init and main()
    5. program runs

    UART & printf 
        - UART is a small device with a few registers
        - each one has an address in the memory map
        - to send a character, the firmware does a normal store instruction that writes the character's value to the UART's data register address
        - the CPU doesn't know or care that it's talking to a device, the hardware sees "write to that address" and routes it to the UART, which sends the byte down a wire