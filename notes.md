to run:
g++ -std=c++17 -Wall -o test main.cpp device.cpp cpu.cpp elf.cpp network.cpp
./test

riscv-none-elf-gcc -march=rv32i -mabi=ilp32 -nostdlib -ffreestanding -O1 -T link.ld -o hello.elf start.S main.c

from a video: a computer has at least one CPU, a CPU (fetch, decode, execute) a continuous stream of instructions called a program. program instructions are then expressed in machine language, each machine language instruction is binary value. to simplify these machine language programs, we use a set of mnemonics called an assembly language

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

        it's important to note that the CPU is completely blind to the ELF format. compiler & linker creates the ELF file, translating the C code into machine bytes and organizes them into ELF sections (.text, .data, .bss) then the operating system parses and strips the ELF file, placing the code in RAM, mapping those memory regions, and setting up the stack.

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



design choices:
    
    C++ file:
        CPU()
            public:
                fetch()
                decode()
                execute()

            private:
                // i think these memories need to be visible to other peripherals like UART
                RAM - temporary memory for the stack and variables while the program runs
                Flash - where programs instructions live, CPU fetches from here
                
        Parent class - Device()
            // this class says "anything on the bus can be read and written"
            // it has no storage and no behavior of its own, it exists so the bus can call read and write without caring what's behind it
            public:
                read()
                write()

        Children class - UART(), RAM(), Flash()

            Name             Origin             Length
            FLASH            0x08000000         0x00010000   (64 KB)
            RAM              0x20000000         0x00010000   (64 KB)
            UART             0x40000000         0x00000100   (256 bytes)

            put the stop register inside the UART's range, so the UART has two registers, say data at offset 0 and stop at offset 4, which is 0x40000004

            RAM()
                // a plain block of bytes
                // write a value to an address and it remembers it
                // read that address and it gives the value back
                // it holds the stack and variables while the program runs

            Flash()
                // same block of bytes, but the CPU is not allowed to write to it
                // holds the programs instructions
                // needs one extra back door so the loader can put the program in before the CPU starts, since a normal write is refused

            UART()
                // no storage, only two special mailboxes
                // when the firmware writes a character to offset 0, the UART sends that character out, to the terminal first and to the TCP socket later
                // when it writes to offset 4, the emulator stops
                // reading from it can return a fixed value for now

        Bus()
            // like the receptionist with a directory
            // it knows what each of the addresses (origin - origin+length) belong to and when the CPU says "read this address", the bus looks up the owner and passes the request on.
            // if nobody owns the address, it reports failure
        
        Loader:
            // a separate piece of code that runs once before the CPU starts, it reads the ELF file, copies each loadable chunk to its address through the flash back door, and gives the CPU its starting pc. it plays the part of the flash programmer

        main.cpp:
            // builds everything, wires it together, and starts it: create RAM, Flash and UART, give them to the bus, create the CPUO with the bus, run the loader, then run the CPU loop

    C file:
        simple program (ex. hello world)
        startup file (look at notes above)
        linker file (look at notes above)
            these are for making the ELF stuff for the CPU
        

    general flow so i don't get lost:

        phase 1:
            1. so we have the C program (file #1), the RISCV compiler turns it into RISCV assembly instructions.
                1.1. startup file (file #2): small file on the firmware side, written next to the linker script, and the compiler builds it into the ELF along with main. not part of the emulator, linker script is set up so the startup code sits first in flash, which makes it the entry point, the CPU's first instruction is the first instruction of the startup code
                    1.1.1. sets up the stack pointer to the top of RAM, clears the uninitialized gloals, calls main 
                1.2. the linker (file #3) is a build time tool that runs when the firmware is compiled. it uses the linker script to decide the address of every piece, the output is the ELF file, the emulator's memory has to match them, and we already picked them in the table above (we do NOT write)
                    1.2.1. the ELF file holds the actual instructions, as bytes in a section called .text, plus initialized data, plus the addresses where each chunk belongs.

        phase 2:
            1. create the memory, RAM and Flash
            2. the loader takes the finished ELF, reads what the linker decided, and copies the bytes into the emulated Flash and RAM at those addresses; it puts the instructions into Flash before the CPU wakes up (we DO write)
                2.1. we need to parse through the ELF file: read the header, find the loadable pieces, copy each to its address, set the program counter to the entry point. 
            3. then set the pc (program counter) to the entry point
            4. only now does the CPU "wake up" and loops: fetch the instruction at pc, decode it, execute it, repeat


    What to write first: the Device parent class, then RAM and Flash on top of it, then the bus that routes by address, then the register file and the pc. Test the bus by hand, with no CPU running yet. Store a 32-bit value through the bus, then read it back one byte at a time. RISC-V is little-endian, so work out what order those four bytes come back in, and why that matters when the CPU fetches an instruction. Write what you expect before you run it. Then paste what you wrote and I'll tell you what to check.