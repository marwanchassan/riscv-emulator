ECE 6122 Final Project: RISC-V Emulator
Marwan Hassan (mhassan79)

What it is
A C++ emulator for the RISC-V RV32I instruction set. It loads a real C firmware program (an ELF file) and runs it. The serial port (UART) of the emulated chip is sent over a TCP socket, so you can watch the output with netcat. Special topic: sockets.

OS used
macOS on my laptop. I also built and ran it on Georgia Tech PACE-ICE (Linux).

Third party libraries
None. Only the C++ standard library and the normal POSIX socket headers that come with macOS and Linux.
To rebuild the firmware (optional, the .elf files are already included) I used the xPack RISC-V GNU toolchain: https://xpack-dev-tools.github.io/riscv-none-elf-gcc-xpack/

How to build
Needs g++ with C++17 and make.
make

How to run
Print the UART output in the terminal (port 0 means no socket):
./emulator firmware/hello.elf 0

Use the socket (default port 5555). The emulator waits for a client, so open a second terminal and run nc localhost 5555:
./emulator firmware/rvtest.elf

Other programs: firmware/timer.elf (timer interrupt demo), firmware/bench.elf (speed test), firmware/rvtest.elf (72 self checking tests).

Run all checks:
make check

Run the fuzzer (random inputs):
make fuzz
./fuzz

Rebuild a firmware file (from inside the firmware folder):
riscv-none-elf-gcc -march=rv32i_zicsr -mabi=ilp32 -nostdlib -ffreestanding -O1 -T link.ld -o timer.elf start.S timer.c

Files
cpu.cpp/hpp: the CPU
device.cpp/hpp: Bus, RAM, Flash, UART, Timer
elf.cpp/hpp: loads the ELF into flash
network.cpp/hpp: TCP server for the UART
main.cpp: the emulator program
tests.cpp: small unit tests
fuzz.cpp: the fuzzer
firmware/: the C and assembly programs that run on the emulator