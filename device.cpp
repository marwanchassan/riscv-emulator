#include "device.hpp"
#include "network.hpp"

#include <cstdint>
#include <vector>
#include <iostream>

RAM::RAM(uint32_t size) : byte_array(size, 0) {}

bool RAM::read(uint32_t offset, uint8_t size_in_bytes, uint32_t &value) {
    if (size_in_bytes != 1 && size_in_bytes != 2 && size_in_bytes != 4) {
        return false;
    }

    if (size_in_bytes > byte_array.size() || offset > byte_array.size() - size_in_bytes) {
        return false;
    }

    value = 0;
    for (int i = 0; i < size_in_bytes; i++) {
        value = value | (static_cast<uint32_t>(byte_array[offset + i]) << (8 * i));
    }

    return true;
}

bool RAM::write(uint32_t offset, uint8_t size_in_bytes, uint32_t value) {
    if (size_in_bytes != 1 && size_in_bytes != 2 && size_in_bytes != 4) {
        return false;
    }

    if (size_in_bytes > byte_array.size() || offset > byte_array.size() - size_in_bytes) {
        return false;
    }
    for (int i = 0; i < size_in_bytes; i++) {
        byte_array[offset + i] = (value >> (8 * i)) & 0xFF;
    }
    return true;
}

Flash::Flash(uint32_t size) : byte_array(size, 0) {}

bool Flash::read(uint32_t offset, uint8_t size_in_bytes, uint32_t &value) {
    if (size_in_bytes != 1 && size_in_bytes != 2 && size_in_bytes != 4) {
        return false;
    }

    if (size_in_bytes > byte_array.size() || offset > byte_array.size() - size_in_bytes) {
        return false;
    }

    value = 0;
    for (int i = 0; i < size_in_bytes; i++) {
        value = value | (static_cast<uint32_t>(byte_array[offset + i]) << (8 * i));
    }

    return true;
}

bool Flash::write(uint32_t offset, uint8_t size_in_bytes, uint32_t value) {
    return false;
}

bool Flash::load(uint32_t offset, const uint8_t* data, uint32_t length) {
    if (length > byte_array.size() || offset > byte_array.size() - length || data == NULL) {
        return false;
    }

    for (uint32_t i = 0; i < length; i++) {
        byte_array[offset + i] = data[i];
    }

    return true;
}
bool UART::read(uint32_t offset, uint8_t size_in_bytes, uint32_t &value) {
    value = 0;
    return offset < 8;
}

bool UART::write(uint32_t offset, uint8_t size_in_bytes, uint32_t value) {
    if (offset == 0) {
        char c = static_cast<char>(value & 0xFF);
        if (net != nullptr && net->connected()) {
            net->send_byte(c);
        } else {
            std::cout << c << std::flush;
        }
        return true;
    }

    if (offset == 4) {
        stop = true;
        return true;
    }

    return false;
}

bool UART::stopped() const {
    return stop;
}

void UART::set_network(TcpServer *n) {
    net = n;
}

// reads mtime at offset 0 or mtimecmp at offset 4, 4 byte accesses only
bool Timer::read(uint32_t offset, uint8_t size_in_bytes, uint32_t &value) {
    if (size_in_bytes != 4) {
        return false;
    }
    if (offset == 0) {
        value = mtime;
        return true;
    }
    if (offset == 4) {
        value = mtimecmp;
        return true;
    }
    return false;
}

// writes mtime at offset 0 or mtimecmp at offset 4
bool Timer::write(uint32_t offset, uint8_t size_in_bytes, uint32_t value) {
    if (size_in_bytes != 4) {
        return false;
    }
    if (offset == 0) {
        mtime = value;
        return true;
    }
    if (offset == 4) {
        mtimecmp = value;
        return true;
    }
    return false;
}

// called once per instruction, the timer counts instructions
void Timer::tick() {
    mtime++;
}

// true when the compare value has been reached
bool Timer::pending() const {
    return mtime >= mtimecmp;
}


void Bus::add(uint32_t start, uint32_t length, Device* device) {
    Entry entry = {start, length, device};
    entries.push_back(entry);
}

bool Bus::read(uint32_t addr, uint8_t size_in_bytes, uint32_t &value) {
    for (size_t i = 0; i < entries.size(); i++) {
        if (addr >= entries[i].start && addr - entries[i].start < entries[i].length) {
            return entries[i].device->read(addr - entries[i].start, size_in_bytes, value);
        }
    }
    return false;
}

bool Bus::write(uint32_t addr, uint8_t size_in_bytes, uint32_t value) {
    for (size_t i = 0; i < entries.size(); i++) {
        if (addr >= entries[i].start && addr - entries[i].start < entries[i].length) {
            return entries[i].device->write(addr - entries[i].start, size_in_bytes, value);
        }
    }
    return false;
}