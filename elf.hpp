#pragma once

#include <cstdint>
#include <string>
#include "device.hpp"

// reads a 32 bit riscv elf file and copies its loadable pieces into flash
// path: the elf file to read
// flash: the flash device the bytes go into
// flash_base: the address flash starts at in the memory map
// entry: gets filled with the address the program starts running at
// returns false and prints why if the file is not a valid riscv32 elf
bool load_elf(const std::string &path, Flash &flash, uint32_t flash_base, uint32_t &entry);