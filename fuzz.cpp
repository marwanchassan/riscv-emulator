// fuzz.cpp
// throws random instructions and random bus accesses at the emulator to look for crashes
// build with sanitizers so memory errors and undefined behavior get caught

#include <iostream>
#include <random>
#include <vector>

#include "cpu.hpp"
#include "device.hpp"

// pick a value, mixing plain random numbers with addresses that are likely to matter
static uint32_t random_value(std::mt19937 &rng) {
    uint32_t pick = rng() % 6;
    if (pick == 0) {
        return rng();
    } else if (pick == 1) {
        return 0x20000000 + rng() % 0x10020 - 16;   // around ram, including the edges
    } else if (pick == 2) {
        return 0x08000000 + rng() % 0x10020 - 16;   // around flash
    } else if (pick == 3) {
        return 0x40000000 + rng() % 0x120 - 16;     // around the uart
    } else if (pick == 4) {
        return 0xFFFFFFFF - rng() % 16;             // top of the address space, tests wraparound
    }
    return rng() % 64;                              // small numbers
}

// half the time fully random, half the time a random word with a real opcode forced in
static uint32_t random_instruction(std::mt19937 &rng) {
    uint32_t inst = rng();
    if (rng() % 2 == 0) {
        const uint32_t opcodes[9] = {0x37, 0x17, 0x13, 0x33, 0x03, 0x23, 0x63, 0x6F, 0x67};
        inst = (inst & ~0x7Fu) | opcodes[rng() % 9];
    }
    return inst;
}

int main() {
    std::mt19937 rng(12345);
    const int COUNT = 1000000;

    Flash flash(0x10000);
    RAM ram(0x10000);
    UART uart;
    Bus bus;
    bus.add(0x08000000, 0x10000, &flash);
    bus.add(0x20000000, 0x10000, &ram);
    bus.add(0x40000000, 0x100, &uart);

    // part 1: one random instruction with random registers, run through the cpu
    uint64_t executed = 0;
    uint64_t rejected = 0;
    for (int i = 0; i < COUNT; i++) {
        uint32_t inst = random_instruction(rng);
        uint8_t bytes[4] = {static_cast<uint8_t>(inst), static_cast<uint8_t>(inst >> 8),
                            static_cast<uint8_t>(inst >> 16), static_cast<uint8_t>(inst >> 24)};
        flash.load(0, bytes, 4);
        CPU cpu(&bus, 0x08000000);
        for (int r = 1; r < 32; r++) {
            cpu.set_reg(r, random_value(rng));
        }
        if (cpu.step()) {
            executed++;
        } else {
            rejected++;
        }
    }

    // part 2: random reads and writes straight at the bus, including bad sizes
    uint64_t accepted = 0;
    uint64_t refused = 0;
    const uint8_t sizes[8] = {0, 1, 2, 3, 4, 5, 8, 255};
    for (int i = 0; i < COUNT; i++) {
        uint32_t addr = random_value(rng);
        uint8_t size = sizes[rng() % 8];
        uint32_t value = rng();
        bool ok;
        if (rng() % 2 == 0) {
            ok = bus.write(addr, size, value);
        } else {
            ok = bus.read(addr, size, value);
        }
        if (ok) {
            accepted++;
        } else {
            refused++;
        }
    }

    // part 3: random flash loads with random offsets and lengths
    std::vector<uint8_t> big(0x20000, 0xAA);
    uint64_t loads_ok = 0;
    uint64_t loads_refused = 0;
    for (int i = 0; i < COUNT / 10; i++) {
        uint32_t offset = random_value(rng);
        uint32_t length = rng() % 0x12000;
        if (flash.load(offset, big.data(), length)) {
            loads_ok++;
        } else {
            loads_refused++;
        }
    }

    std::cout << "random instructions: " << COUNT << " (executed " << executed
              << ", rejected " << rejected << ")" << std::endl;
    std::cout << "random bus accesses: " << COUNT << " (accepted " << accepted
              << ", refused " << refused << ")" << std::endl;
    std::cout << "random flash loads: " << COUNT / 10 << " (ok " << loads_ok
              << ", refused " << loads_refused << ")" << std::endl;
    std::cout << "finished with no crashes" << std::endl;
    return 0;
}