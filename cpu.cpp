#include "cpu.hpp"

// starts with all registers zero and pc at the start address
CPU::CPU(Bus* bus, uint32_t start_pc) {
    this->bus = bus;
    pc = start_pc;
    for (int i = 0; i < 32; i++) {
        regs[i] = 0;
    }
}

// x0 always reads as 0
uint32_t CPU::get_reg(uint32_t index) const {
    if (index == 0) {
        return 0;
    }
    return regs[index];
}

// writes to x0 are thrown away
void CPU::set_reg(uint32_t index, uint32_t value) {
    if (index == 0) {
        return;
    }
    regs[index] = value;
}

uint32_t CPU::get_pc() const {
    return pc;
}

// runs one instruction, returns false on a bad opcode or bad memory address
bool CPU::step() {
    // timer interrupt: pending, enabled in mie, and global enable on in mstatus
    // this has to happen before the fetch so we fetch from the handler
    if (timer_irq && (mie & 0x80) && (mstatus & 0x8)) {
        mepc = pc;
        mcause = 0x80000007;
        mstatus = (mstatus | 0x80) & ~0x8u;   // MPIE = 1 (MIE was 1), MIE = 0
        pc = mtvec & ~3u;
    }

    // fetch the 4 byte instruction
    uint32_t inst = 0;
    if (!bus->read(pc, 4, inst)) {
        return false;
    }

    // pull the fields out of the instruction word
    uint32_t opcode = inst & 0x7F;
    uint32_t rd = (inst >> 7) & 0x1F;
    uint32_t funct3 = (inst >> 12) & 0x7;
    uint32_t rs1 = (inst >> 15) & 0x1F;
    uint32_t rs2 = (inst >> 20) & 0x1F;
    uint32_t funct7 = (inst >> 25) & 0x7F;

    uint32_t a = get_reg(rs1);
    uint32_t b = get_reg(rs2);

    // the immediates for each instruction format, sign extended
    int32_t imm_i = static_cast<int32_t>(inst) >> 20;
    int32_t imm_s = static_cast<int32_t>((static_cast<int32_t>(inst & 0xFE000000) >> 20) | ((inst >> 7) & 0x1F));
    int32_t imm_b = static_cast<int32_t>((static_cast<int32_t>(inst & 0x80000000) >> 19)
                  | ((inst & 0x80) << 4) | ((inst >> 20) & 0x7E0) | ((inst >> 7) & 0x1E));
    int32_t imm_j = static_cast<int32_t>((static_cast<int32_t>(inst & 0x80000000) >> 11)
                  | (inst & 0xFF000) | ((inst >> 9) & 0x800) | ((inst >> 20) & 0x7FE));

    uint32_t next_pc = pc + 4;

    if (opcode == 0x37) {
        // lui
        set_reg(rd, inst & 0xFFFFF000);
    } else if (opcode == 0x17) {
        // auipc
        set_reg(rd, pc + (inst & 0xFFFFF000));
    } else if (opcode == 0x13) {
        // arithmetic with an immediate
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
        // arithmetic with two registers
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
        // loads: lb, lh, lw, lbu, lhu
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
        // stores: sb, sh, sw
        uint32_t addr = a + imm_s;
        if (funct3 == 0) { if (!bus->write(addr, 1, b)) { return false; } }
        else if (funct3 == 1) { if (!bus->write(addr, 2, b)) { return false; } }
        else if (funct3 == 2) { if (!bus->write(addr, 4, b)) { return false; } }
        else { return false; }
    } else if (opcode == 0x63) {
        // branches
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
        // jal
        set_reg(rd, pc + 4);
        next_pc = pc + imm_j;
    } else if (opcode == 0x67) {
        // jalr
        set_reg(rd, pc + 4);
        next_pc = (a + imm_i) & ~1u;
    } else if (opcode == 0x73) {
        // csr instructions and mret
        if (funct3 == 0) {
            if (inst == 0x30200073) {
                // mret: MIE = MPIE, MPIE = 1, jump back to mepc
                if (mstatus & 0x80) {
                    mstatus |= 0x8;
                } else {
                    mstatus &= ~0x8u;
                }
                mstatus |= 0x80;
                next_pc = mepc;
            } else {
                return false;   // ecall and ebreak not supported
            }
        } else {
            uint32_t csr = inst >> 20;
            uint32_t src = (funct3 >= 5) ? rs1 : a;   // immediate versions use the rs1 field itself
            uint32_t old = 0;
            if (!read_csr(csr, old)) { return false; }
            uint32_t new_value = old;
            bool do_write = true;
            if (funct3 == 1 || funct3 == 5) {
                new_value = src;                 // csrrw, csrrwi
            } else if (funct3 == 2 || funct3 == 6) {
                new_value = old | src;           // csrrs, csrrsi (set bits)
                do_write = (rs1 != 0);
            } else if (funct3 == 3 || funct3 == 7) {
                new_value = old & ~src;          // csrrc, csrrci (clear bits)
                do_write = (rs1 != 0);
            } else {
                return false;
            }
            if (do_write && !write_csr(csr, new_value)) { return false; }
            set_reg(rd, old);
        }
    } else {
        return false;
    }

    pc = next_pc;
    return true;
}

// main calls this every instruction to tell the cpu if the timer is pending
void CPU::set_timer_irq(bool pending) {
    timer_irq = pending;
}

// reads a csr by its number, false if we don't have that csr
bool CPU::read_csr(uint32_t number, uint32_t &value) {
    if (number == 0x300) {
        value = mstatus;
    } else if (number == 0x304) {
        value = mie;
    } else if (number == 0x305) {
        value = mtvec;
    } else if (number == 0x341) {
        value = mepc;
    } else if (number == 0x342) {
        value = mcause;
    } else if (number == 0x344) {
        value = timer_irq ? 0x80 : 0;
    } else {
        return false;
    }
    return true;
}

// writes a csr by its number, mstatus and mie only keep the bits we use
bool CPU::write_csr(uint32_t number, uint32_t value) {
    if (number == 0x300) {
        mstatus = value & 0x88;
    } else if (number == 0x304) {
        mie = value & 0x80;
    } else if (number == 0x305) {
        mtvec = value;
    } else if (number == 0x341) {
        mepc = value;
    } else if (number == 0x342) {
        mcause = value;
    } else if (number == 0x344) {
        // mip is read only here, the timer controls it
    } else {
        return false;
    }
    return true;
}