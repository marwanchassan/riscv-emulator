#pragma once

#include <cstdint>
#include <vector>

class Device {
    // anything that sits on the bus, every device has a read and a write
    public:
        // empty cleanup so child classes get deleted properly
        virtual ~Device() = default;

        // get size_in_bytes bytes starting at offset, put them in value
        virtual bool read(uint32_t offset, uint8_t size_in_bytes, uint32_t &value) = 0;

        // put the bytes of value into the device starting at offset
        virtual bool write(uint32_t offset, uint8_t size_in_bytes, uint32_t value) = 0;
};

class RAM : public Device {
    // a block of bytes the program can read and change
    public:
        // makes the byte array this many bytes big, all zeros
        RAM(uint32_t size);

        // read bytes out of the array (little endian)
        // little endian is {0x78, 0x56, 0x34, 0x12} gets read as 0x12345678
        // also size_in_bytes can only be 1, 2, or 4 because those are the three sizes RISC V loads come in (byte, halfword, word)
        virtual bool read(uint32_t offset, uint8_t size_in_bytes, uint32_t &value) override;

        // write bytes into the array (little endian)
        virtual bool write(uint32_t offset, uint8_t size_in_bytes, uint32_t value) override;

    private:
        std::vector<uint8_t> byte_array;
};

class Flash : public Device {
    // same as ram but the cpu cant write to it
    public:
        // makes the byte array this many bytes big, all zeros
        Flash(uint32_t size);

        // read bytes out of the array (little endian)
        virtual bool read(uint32_t offset, uint8_t size_in_bytes, uint32_t &value) override;

        // always refuses, flash is read only for the cpu
        virtual bool write(uint32_t offset, uint8_t size_in_bytes, uint32_t value) override;

        // loader only: copies length bytes from data into flash at offset
        bool load(uint32_t offset, const uint8_t* data, uint32_t length);

    private:
        std::vector<uint8_t> byte_array;
};

class TcpServer;

class UART : public Device {
    // the printing device, only has two registers
    public:
        // returns a fixed value for now
        virtual bool read(uint32_t offset, uint8_t size_in_bytes, uint32_t &value) override;

        // offset 0 write sends a char, offset 4 write stops the emulator
        virtual bool write(uint32_t offset, uint8_t size_in_bytes, uint32_t value) override;

        // true once the firmware wrote to the stop register
        bool stopped() const;

        // give the uart a network connection to send its output over
        void set_network(TcpServer *n);

    private:
        bool stop = false;
        TcpServer *net = nullptr;
};

class Timer : public Device {
    public:
        bool read(uint32_t offset, uint8_t size_in_bytes, uint32_t &value) override;
        bool write(uint32_t offset, uint8_t size_in_bytes, uint32_t value) override;
        void tick();
        bool pending() const;
    private:
        uint32_t mtime = 0;
        uint32_t mtimecmp = 0xFFFFFFFF;
};

class Bus {
    // the directory, finds which device owns an address and passes the request on
    public:
        // register a device that owns addresses start to start + length
        void add(uint32_t start, uint32_t length, Device* device);

        // find the device for addr and read from it
        bool read(uint32_t addr, uint8_t size_in_bytes, uint32_t &value);

        // find the device for addr and write to it
        bool write(uint32_t addr, uint8_t size_in_bytes, uint32_t value);

    private:
        struct Entry {
            uint32_t start;
            uint32_t length;
            Device* device;
        };
        std::vector<Entry> entries;
};