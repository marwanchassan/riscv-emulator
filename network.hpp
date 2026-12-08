#pragma once

#include <cstdint>

// a tiny tcp server that sends the uart output to one connected client
class TcpServer {
    public:
        TcpServer();
        ~TcpServer();

        // open a listening socket on this port, false if it fails
        bool start(uint16_t port);

        // block until one client connects, false if it fails
        bool wait_for_client();

        // true once a client is connected
        bool connected() const;

        // send one byte to the client
        void send_byte(uint8_t byte);

        // how many bytes have been sent so far (for the report)
        uint64_t bytes_sent() const;

    private:
        int listen_fd;
        int client_fd;
        uint64_t sent;
};