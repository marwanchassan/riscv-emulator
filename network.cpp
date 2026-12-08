#include "network.hpp"

#include <csignal>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/socket.h>
#include <unistd.h>

// sets everything to "nothing open yet"
TcpServer::TcpServer() {
    listen_fd = -1;
    client_fd = -1;
    sent = 0;
}

// close both sockets when the server goes away
TcpServer::~TcpServer() {
    if (client_fd >= 0) {
        close(client_fd);
    }
    if (listen_fd >= 0) {
        close(listen_fd);
    }
}

// makes the listening socket on this port
bool TcpServer::start(uint16_t port) {
    // if the client disconnects, send() should return an error instead of killing us
    signal(SIGPIPE, SIG_IGN);

    listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_fd < 0) {
        return false;
    }

    // lets us reuse the port right after the program exits
    int yes = 1;
    setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));

    sockaddr_in addr = {};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(port);

    if (bind(listen_fd, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) < 0) {
        return false;
    }
    return listen(listen_fd, 1) == 0;
}

// waits here until a client connects, then keeps that connection
bool TcpServer::wait_for_client() {
    client_fd = accept(listen_fd, nullptr, nullptr);
    if (client_fd < 0) {
        return false;
    }

    // send every byte right away instead of waiting to batch them up
    int yes = 1;
    setsockopt(client_fd, IPPROTO_TCP, TCP_NODELAY, &yes, sizeof(yes));
    return true;
}

// true if a client is connected right now
bool TcpServer::connected() const {
    return client_fd >= 0;
}

// sends one byte, if the send fails the client left so we close it
void TcpServer::send_byte(uint8_t byte) {
    if (client_fd < 0) {
        return;
    }
    if (send(client_fd, &byte, 1, 0) < 0) {
        // client went away
        close(client_fd);
        client_fd = -1;
        return;
    }
    sent++;
}

// total bytes sent, used for the report
uint64_t TcpServer::bytes_sent() const {
    return sent;
}