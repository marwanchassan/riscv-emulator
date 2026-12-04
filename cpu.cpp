#include "cpu.hpp"

CPU::CPU(Bus* bus, uint32_t start_pc) {
    this->bus = bus;
    pc = start_pc;
    for (int i = 0; i < 32; i++) {
        regs[i] = 0;
    }
}

uint32_t CPU::get_reg(uint32_t index) const {
    if (index == 0) {
        return 0;
    }
    return regs[index];
}

void CPU::set_reg(uint32_t index, uint32_t value) {
    if (index == 0) {
        return;
    }
    regs[index] = value;
}

uint32_t CPU::get_pc() const {
    return pc;
}

bool CPU::step() {
    uint32_t inst = 0;
    if (!bus->read(pc, 4, inst)) {
        return false;
    }

    uint32_t opcode = inst & 0x7F;
    uint32_t rd = (inst >> 7) & 0x1F;
    uint32_t funct3 = (inst >> 12) & 0x7;
    uint32_t rs1 = (inst >> 15) & 0x1F;
    uint32_t rs2 = (inst >> 20) & 0x1F;
    uint32_t funct7 = (inst >> 25) & 0x7F;

    uint32_t a = get_reg(rs1);
    uint32_t b = get_reg(rs2);
    int32_t imm_i = static_cast<int32_t>(inst) >> 20;
    int32_t imm_