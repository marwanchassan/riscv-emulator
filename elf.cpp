#include "elf.hpp"

#include <fstream>
#include <iostream>
#include <iterator>
#include <vector>

// read 2 bytes out of the file buffer (elf files are little endian here)
static uint16_t get16(const std::vector<uint8_t> &d, uint32_t off) {
    return d[off] | (d[off + 1] << 8);
}

// read 4 bytes out of the file buffer
static uint32_t get32(const std::vector<uint8_t> &d, uint32_t off) {
    return d[off] | (d[off + 1] << 8) | (d[off + 2] << 16) |
           (static_cast<uint32_t>(d[off + 3]) << 24);
}

// checks the elf header, then copies each loadable segment into flash
bool load_elf(const std::string &path, Flash &flash, uint32_t flash_base, uint32_t &entry) {
    // read the whole file into a buffer
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        std::cout << "cant open " << path << std::endl;
        return false;
    }
    std::vector<uint8_t> data((std::istreambuf_iterator<char>(file)),
                              std::istreambuf_iterator<char>());

    // a 32 bit elf header is 52 bytes
    if (data.size() < 52) {
        std::cout << "file too small to be an elf" << std::endl;
        return false;
    }

    // magic number at the start of every elf file
    if (data[0] != 0x7F || data[1] != 'E' || data[2] != 'L' || data[3] != 'F') {
        std::cout << "not an elf file" << std::endl;
        return false;
    }

    // byte 4: 1 means 32 bit, byte 5: 1 means little endian
    if (data[4] != 1 || data[5] != 1) {
        std::cout << "elf is not 32 bit little endian" << std::endl;
        return false;
    }

    // machine type 243 is riscv, ignore anything else
    if (get16(data, 18) != 243) {
        std::cout << "elf is not for riscv" << std::endl;
        return false;
    }

    // where to start running, and where the list of segments is
    entry = get32(data, 24);
    uint32_t phoff = get32(data, 28);
    uint32_t phentsize = get16(data, 42);
    uint32_t phnum = get16(data, 44);

    for (uint32_t i = 0; i < phnum; i++) {
        uint32_t ph = phoff + i * phentsize;
        if (ph + 32 > data.size()) {
            std::cout << "program header past end of file" << std::endl;
            return false;
        }

        // type 1 is a loadable segment, skip everything else
        if (get32(data, ph) != 1) {
            continue;
        }

        uint32_t offset = get32(data, ph + 4);   // where the bytes are in the file
        uint32_t paddr = get32(data, ph + 12);   // where they go in memory
        uint32_t filesz = get32(data, ph + 16);  // how many bytes to copy

        if (filesz == 0) {
            continue;
        }
        if (offset + filesz > data.size()) {
            std::cout << "segment past end of file" << std::endl;
            return false;
        }

        // copy into flash at (address - where flash starts)
        if (paddr < flash_base || !flash.load(paddr - flash_base, &data[offset], filesz)) {
            std::cout << "segment does not fit in flash" << std::endl;
            return false;
        }
    }
    return true;
}