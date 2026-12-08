#pragma once

#include "device.hpp"

#include <cstdint>

class CPU {
    // the 32 registers, the pc, and a way to reach memory (the bus)
    public:
        // all registers start at 0, pc starts at start_pc
        CPU(Bus* bus, uint32_t start_pc);

        // fetch one instruction and run it, false if something went wrong
        bool step();

        // read a register (x0 always gives 0)
        uint32_t get_reg(uint32_t index) const;

        // write a register (a write to x0 gets thrown away)
        void set_reg(uint32_t index, uint32_t value);

        // where the pc is right now
        uint32_t get_pc() const;

    private:
        uint32_t regs[32];
        uint32_t pc;
        Bus* bus;
};