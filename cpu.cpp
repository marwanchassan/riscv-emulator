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
    int32_t imm_s = static_cast<int32_t>((static_cast<int32_t>(inst & 0xFE000000) >> 20) | ((inst >> 7) & 0x1F));
    int32_t imm_b = static_cast<int32_t>((static_cast<int32_t>(inst & 0x80000000) >> 19)
                  | ((inst & 0x80) << 4) | ((inst >> 20) & 0x7E0) | ((inst >> 7) & 0x1E));
    int32_t imm_j = static_cast<int32_t>((static_cast<int32_t>(inst & 0x80000000) >> 11)
                  | (inst & 0xFF000) | ((inst >> 9) & 0x800) | ((inst >> 20) & 0x7FE));

    uint32_t next_pc = pc + 4;

    if (opcode == 0x37) {
        set_reg(rd, inst & 0xFFFFF000);
    } else if (opcode == 0x17) {
        set_reg(rd, pc + (inst & 0xFFFFF000));
    } else if (opcode == 0x13) {
        uint32_t shamt = rs2;
        if (funct3 == 0) { set_reg(rd, a + imm_i); }
        else if (funct3 == 2) { set_reg(rd, static_cast<int32_t>(a) < imm_i ? 1 : 0); }
        else if (funct3 == 3) { set_reg(rd, a < static_cast<uint32_t>(imm_i) ? 1 : 0); }
        else if (funct3 == 4) { set_reg(rd, a ^ imm_i); }
        else if (funct3 == 6) { set_reg(rd, a | imm_i); }
        else if (funct3 == 7) { set_reg(rd, a & imm_i); }
        else if (funct3 == 1) { set_reg(rd, a << shamt); }
        else if (funct3 == 5 && funct7 == 0x00) { set_reg(rd, a >> shamt); }
        else if (funct3 == 5 && funct7 == 0x20) { set_reg(rd, static_cast<int32_t>(a) >> shamt); }
        else { return false; }
    } else if (opcode == 0x33) {
        if (funct3 == 0 && funct7 == 0x00) { set_reg(rd, a + b); }
        else if (funct3 == 0 && funct7 == 0x20) { set_reg(rd, a - b); }
        else if (funct3 == 1) { set_reg(rd, a << (b & 0x1F)); }
        else if (funct3 == 2) { set_reg(rd, static_cast<int32_t>(a) < static_cast<int32_t>(b) ? 1 : 0); }
        else if (funct3 == 3) { set_reg(rd, a < b ? 1 : 0); }
        else if (funct3 == 4) { set_reg(rd, a ^ b); }
        else if (funct3 == 5 && funct7 == 0x00) { set_reg(rd, a >> (b & 0x1F)); }
        else if (funct3 == 5 && funct7 == 0x20) { set_reg(rd, static_cast<int32_t>(a) >> (b & 0x1F)); }
        else if (funct3 == 6) { set_reg(rd, a | b); }
        else if (funct3 == 7) { set_reg(rd, a & b); }
        else { return false; }
    } else if (opcode == 0x03) {
        uint32_t addr = a + imm_i;
        uint32_t v = 0;
        uint8_t size = 4;
        if (funct3 == 0 || funct3 == 4) { size = 1; }
        else if (funct3 == 1 || funct3 == 5) { size = 2; }
        else if (funct3 != 2) { return false; }
        if (!bus->read(addr, size, v)) { return false; }
        if (funct3 == 0) { v = static_cast<int32_t>(static_cast<int8_t>(v)); }
        else if (funct3 == 1) { v = static_cast<int32_t>(static_cast<int16_t>(v)); }
        set_reg(rd, v);
    } else if (opcode == 0x23) {
        uint32_t addr = a + imm_s;
        if (funct3 == 0) { if (!bus->write(addr, 1, b)) { return false; } }
        else if (funct3 == 1) { if (!bus->write(addr, 2, b)) { return false; } }
        else if (funct3 == 2) { if (!bus->write(addr, 4, b)) { return false; } }
        else { return false; }
    } else if (opcode == 0x63) {
        bool take = false;
        if (funct3 == 0) { take = (a == b); }
        else if (funct3 == 1) { take = (a != b); }
        else if (funct3 == 4) { take = static_cast<int32_t>(a) < static_cast<int32_t>(b); }
        else if (funct3 == 5) { take = static_cast<int32_t>(a) >= static_cast<int32_t>(b); }
        else if (funct3 == 6) { take = (a < b); }
        else if (funct3 == 7) { take = (a >= b); }
        else { return false; }
        if (take) { next_pc = pc + imm_b; }
    } else if (opcode == 0x6F) {
        set_reg(rd, pc + 4);
        next_pc = pc + imm_j;
    } else if (opcode == 0x67) {
        set_reg(rd, pc + 4);
        next_pc = (a + imm_i) & ~1u;
    } else {
        return false;
    }

    pc = next_pc;
    return true;
}