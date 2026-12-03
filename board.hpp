#pragma once

#include <iostream>
#include <string>
#include <cstdint>
#include <vector>

class CPU {};

class Device {
    // what does each device have/use/need

    // each device has a spot in memory (origin and length)
    // can be read from / can be written to

    public: // accesible by anywhere in the program
        virtual ~Device();
        virtual bool read(uint32_t offset, uint8_t size_in_bytes, uint32_t &value) = 0;
        virtual bool write(uint32_t offset, uint8_t size_in_bytes, uint32_t value) = 0;

    //protected: // accessible by child classes, hidden from outside
};

class RAM : public Device {
    // owns: a byte array
    // read:  fill in, using the array
    // write: fill in, using the array

    public:
        RAM();
        virtual bool read(uint32_t offset, uint8_t size_in_bytes, uint32_t &value) override;
        virtual bool write(uint32_t offset, uint8_t size_in_bytes, uint32_t value) override;

    private: // accessible only within the same class
        std::vector<uint8_t> byte_array;
};

class Flash : public Device {
    // like RAM, but write refuses
    // plus one extra function only the loader calls

    public:
    
    private:
};

class UART : public Device {
    // write at offset 0: send the byte somewhere
    // write at offset 4: tell the emulator to stop
    // read: return something fixed
    
    public:
    
    private:
};

class Bus {
    // owns: a list of entries, each with a start, a length, and a pointer to a Device
    // add(start, length, device pointer)
    // read(addr, size):
    //     find the entry whose range contains addr
    //     if none, report failure
    //     otherwise ask that device to read at (addr - start)
    // write: same idea
    
    


};