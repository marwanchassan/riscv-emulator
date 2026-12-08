#pragma once
#include "device.hpp"
#include <cstdint>

// the cpu: 32 registers, a pc, and a few csrs for the timer interrupt
class CPU {
public:
    CPU(Bus* bus, uint32_t start_pc);

    // runs one instruction, false if something went wrong (bad opcode or bad address)
    bool step();

    uint32_t get_reg(uint32_t index) const;
    void set_reg(uint32_t index, uint32_t value);
    uint32_t get_pc() const;

    // main tells the cpu every instruction if the timer is pending
    void set_timer_irq(bool pending);

private:
    bool read_csr(uint32_t number, uint32_t &value);
    bool write_csr(uint32_t number, uint32_t value);

    uint32_t regs[32];
    uint32_t pc;
    Bus* bus;

    uint32_t mstatus = 0;
    uint32_t mie = 0;
    uint32_t mtvec = 0;
    uint32_t mepc = 0;
    uint32_t mcause = 0;
    bool timer_irq = false;
};