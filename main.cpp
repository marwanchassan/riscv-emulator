// main.cpp
// runs a riscv firmware elf file on the emulator and serves the uart over tcp

#include <chrono>
#include <cstdlib>
#include <iostream>
#include <string>

#include "cpu.hpp"
#include "device.hpp"
#include "elf.hpp"
#include "network.hpp"

// memory map, has to match firmware/link.ld
const uint32_t FLASH_BASE = 0x08000000;
const uint32_t FLASH_SIZE = 0x10000;
const uint32_t RAM_BASE = 0x20000000;
const uint32_t RAM_SIZE = 0x10000;
const uint32_t UART_BASE = 0x40000000;
const uint32_t UART_SIZE = 0x100;
const uint32_t TIMER_BASE = 0x40001000;
const uint32_t TIMER_SIZE = 0x100;

int main(int argc, char *argv[]) {
    if (argc < 2) {
        std::cout << "usage: " << argv[0] << " firmware.elf [port]" << std::endl;
        std::cout << "port 0 skips the socket and prints uart output to the terminal" << std::endl;
        return 1;
    }
    std::string path = argv[1];
    uint16_t port = 5555;
    if (argc >= 3) {
        port = static_cast<uint16_t>(std::atoi(argv[2]));
    }

    // build the machine
    Flash flash(FLASH_SIZE);
    RAM ram(RAM_SIZE);
    UART uart;
    Timer timer;
    Bus bus;
    bus.add(FLASH_BASE, FLASH_SIZE, &flash);
    bus.add(RAM_BASE, RAM_SIZE, &ram);
    bus.add(UART_BASE, UART_SIZE, &uart);
    bus.add(TIMER_BASE, TIMER_SIZE, &timer);

    // load the firmware into flash
    uint32_t entry = 0;
    if (!load_elf(path, flash, FLASH_BASE, entry)) {
        return 1;
    }

    // open the serial port and wait for someone to connect
    TcpServer net;
    if (port != 0) {
        if (!net.start(port)) {
            std::cout << "could not open port " << port << std::endl;
            return 1;
        }
        std::cout << "serial port waiting on port " << port << std::endl;
        net.wait_for_client();
        uart.set_network(&net);
    }

    // run until the firmware writes the stop register or the cpu hits something it cant do
    CPU cpu(&bus, entry);
    uint64_t steps = 0;
    bool ok = true;
    auto start = std::chrono::steady_clock::now();
    while (!uart.stopped()) {
        // the timer counts one tick per instruction and tells the cpu if it is pending
        timer.tick();
        cpu.set_timer_irq(timer.pending());
        if (!cpu.step()) {
            ok = false;
            break;
        }
        steps++;
    }
    auto end = std::chrono::steady_clock::now();
    double seconds = std::chrono::duration<double>(end - start).count();

    // summary for the report
    if (!ok) {
        std::cout << "cpu stopped at pc " << std::hex << cpu.get_pc() << std::dec << std::endl;
    }
    std::cout << "instructions run: " << steps << std::endl;
    std::cout << "time: " << seconds << " s" << std::endl;
    std::cout << "speed: " << steps / seconds / 1e6 << " million instructions per second" << std::endl;
    std::cout << "bytes sent over socket: " << net.bytes_sent() << std::endl;
    return ok ? 0 : 1;
}