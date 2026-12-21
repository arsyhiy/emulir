#include "machine/cards/s100_uart_card.hpp"
#include "machine/SerialBridge/serial_bridge.hpp"

#include <atomic>
#include <cassert>
#include <chrono>
#include <thread>

#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>

int main() {
    altair::s100::UARTCard uart(false, 0x10);
    terminal::SerialBridge bridge(uart);
    std::atomic<bool> stop{false};
    std::thread bridgeThread([&] {
        bridge.run(stop);
    });

    const int client = ::socket(AF_INET, SOCK_STREAM, 0);
    assert(client >= 0);
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    address.sin_port = htons(8765);

    bool connected = false;
    for (int attempt = 0; attempt < 50 && !connected; ++attempt) {
        if (::connect(client, reinterpret_cast<sockaddr*>(&address), sizeof(address)) == 0) {
            connected = true;
        } else {
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
        }
    }
    assert(connected);

    timeval timeout{1, 0};
    assert(::setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) == 0);

    uart.output(0x11, 'O');
    uart.output(0x11, 'K');
    char received[2]{};
    const auto count = ::recv(client, received, sizeof(received), MSG_WAITALL);
    assert(count == 2);
    assert(received[0] == 'O' && received[1] == 'K');

    ::close(client);
    stop.store(true);
    bridgeThread.join();
    return 0;
}
