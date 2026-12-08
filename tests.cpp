#include "device.hpp"
#include "cpu.hpp"
#include "elf.hpp"
#include "network.hpp"

#include <iostream>

int main() {

    {
        std::cout << "RAM test" << std::endl;
        RAM ram(64);
        ram.write(0, 4, 0xAABBCCDD);
        uint32_t v = 0;
        for (int i = 0; i < 4; i++) {
            ram.read(i, 1, v);
            std::cout << std::hex << v << std::endl;
        }
        ram.read(0, 4, v);
        std::cout << std::hex << v << std::endl;
        bool ok = ram.read(100, 4, v);
        std::cout << ok << std::endl;
    }

    {
        std::cout << "Flash test" << std::endl;
        Flash flash(64);
        uint8_t data[4] = {0x78, 0x56, 0x34, 0x12};
        flash.load(0, data, 4);

        uint32_t v = 0;
        flash.read(0, 4, v);
        std::cout << std::hex << v << std::endl;

        bool ok = flash.write(0, 4, 0xFFFFFFFF);
        std::cout << ok << std::endl;

        flash.read(0, 4, v);
        std::cout << std::hex << v << std::endl;
    }

    {
        std::cout << "Bus test" << std::endl;
        RAM ram(0x10000);
        Flash flash(0x10000);
        UART uart;
        Bus bus;
        bus.add(0x08000000, 0x10000, &flash);
        bus.add(0x20000000, 0x10000, &ram);
        bus.add(0x40000000, 0x100, &uart);

        uint32_t v = 0;
        bus.write(0x20000010, 4, 0x11223344);
        bus.read(0x20000010, 4, v);
        std::cout << std::hex << v << std::endl;

        uint8_t data[4] = {0x78, 0x56, 0x34, 0x12};
        flash.load(0, data, 4);
        bus.read(0x08000000, 4, v);
        std::cout << std::hex << v << std::endl;

        bus.write(0x40000000, 1, 'H');
        bus.write(0x40000000, 1, 'i');
        bus.write(0x40000000, 1, '\n');

        bool ok = bus.write(0x08000000, 4, 0x1);
        std::cout << ok << std::endl;

        ok = bus.read(0x10000000, 4, v);
        std::cout << ok << std::endl;

        bus.write(0x40000004, 4, 1);
        std::cout << uart.stopped() << std::endl;
    }
    
    {
        std::cout << "CPU test" << std::endl;
        Flash flash(0x10000);
        Bus bus;
        bus.add(0x08000000, 0x10000, &flash);

        uint8_t prog[12] = {0x93, 0x00, 0x50, 0x00,
                            0x13, 0x01, 0xF0, 0xFF,
                            0x13, 0x00, 0x50, 0x00};
        flash.load(0, prog, 12);

        CPU cpu(&bus, 0x08000000);
        cpu.step();
        cpu.step();
        cpu.step();
        std::cout << std::hex << cpu.get_reg(1) << std::endl;
        std::cout << std::hex << cpu.get_reg(2) << std::endl;
        std::cout << std::hex << cpu.get_reg(0) << std::endl;
        std::cout << std::hex << cpu.get_pc() << std::endl;
    }

    {
        std::cout << "CPU test 2" << std::endl;
        Flash flash(0x10000);
        Bus bus;
        bus.add(0x08000000, 0x10000, &flash);

        uint8_t prog[28] = {0xB7, 0x50, 0x34, 0x12,
                            0x13, 0x01, 0x70, 0x00,
                            0x93, 0x01, 0x30, 0x00,
                            0x33, 0x02, 0x31, 0x00,
                            0xB3, 0x82, 0x21, 0x40,
                            0x13, 0xD3, 0x12, 0x40,
                            0x97, 0x03, 0x00, 0x00};
        flash.load(0, prog, 28);

        CPU cpu(&bus, 0x08000000);
        for (int i = 0; i < 7; i++) {
            cpu.step();
        }
        std::cout << std::hex << cpu.get_reg(1) << std::endl;
        std::cout << std::hex << cpu.get_reg(4) << std::endl;
        std::cout << std::hex << cpu.get_reg(5) << std::endl;
        std::cout << std::hex << cpu.get_reg(6) << std::endl;
        std::cout << std::hex << cpu.get_reg(7) << std::endl;
        std::cout << std::hex << cpu.get_pc() << std::endl;
    }

    {
        std::cout << "CPU test 3" << std::endl;
        Flash flash(0x10000);
        RAM ram(0x10000);
        Bus bus;
        bus.add(0x08000000, 0x10000, &flash);
        bus.add(0x20000000, 0x10000, &ram);

        uint8_t prog[40] = {0xB7, 0x00, 0x00, 0x20,
                            0x13, 0x01, 0x50, 0x05,
                            0x23, 0xA0, 0x20, 0x00,
                            0x83, 0xA1, 0x00, 0x00,
                            0x63, 0x04, 0x31, 0x00,
                            0x13, 0x02, 0x10, 0x00,
                            0x93, 0x02, 0x90, 0x00,
                            0x6F, 0x03, 0x80, 0x00,
                            0x93, 0x03, 0x10, 0x00,
                            0x13, 0x04, 0x20, 0x00};
        flash.load(0, prog, 40);

        CPU cpu(&bus, 0x08000000);
        for (int i = 0; i < 8; i++) {
            cpu.step();
        }
        std::cout << std::hex << cpu.get_reg(1) << std::endl;
        std::cout << std::hex << cpu.get_reg(3) << std::endl;
        std::cout << std::hex << cpu.get_reg(4) << std::endl;
        std::cout << std::hex << cpu.get_reg(5) << std::endl;
        std::cout << std::hex << cpu.get_reg(6) << std::endl;
        std::cout << std::hex << cpu.get_reg(7) << std::endl;
        std::cout << std::hex << cpu.get_reg(8) << std::endl;
        std::cout << std::hex << cpu.get_pc() << std::endl;
    }
    
        {
        std::cout << "Firmware test" << std::endl;
        Flash flash(0x10000);
        RAM ram(0x10000);
        UART uart;
        Bus bus;
        bus.add(0x08000000, 0x10000, &flash);
        bus.add(0x20000000, 0x10000, &ram);
        bus.add(0x40000000, 0x100, &uart);

        uint32_t entry = 0;
        if (!load_elf("firmware/hello.elf", flash, 0x08000000, entry)) {
            return 1;
        }

        CPU cpu(&bus, entry);
        long steps = 0;
        while (!uart.stopped() && steps < 1000000) {
            if (!cpu.step()) {
                std::cout << "cpu stopped at pc " << std::hex << cpu.get_pc() << std::endl;
                break;
            }
            steps++;
        }
        std::cout << "ran " << std::dec << steps << " instructions" << std::endl;
    }

    {
        std::cout << "Firmware over TCP test" << std::endl;
        Flash flash(0x10000);
        RAM ram(0x10000);
        UART uart;
        Bus bus;
        bus.add(0x08000000, 0x10000, &flash);
        bus.add(0x20000000, 0x10000, &ram);
        bus.add(0x40000000, 0x100, &uart);

        uint32_t entry = 0;
        if (!load_elf("firmware/hello.elf", flash, 0x08000000, entry)) {
            return 1;
        }

        TcpServer net;
        if (!net.start(5555)) {
            std::cout << "could not open port 5555" << std::endl;
            return 1;
        }
        std::cout << "waiting for a client on port 5555" << std::endl;
        net.wait_for_client();
        uart.set_network(&net);

        CPU cpu(&bus, entry);
        long steps = 0;
        while (!uart.stopped() && steps < 1000000) {
            if (!cpu.step()) {
                break;
            }
            steps++;
        }
        std::cout << "ran " << std::dec << steps << " instructions, sent "
                  << net.bytes_sent() << " bytes" << std::endl;
    }

    return 0;
}