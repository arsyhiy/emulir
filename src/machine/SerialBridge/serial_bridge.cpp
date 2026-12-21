/*

serial_bridge.cpp: serial bridge between user's terminal and uart 

*/


#include "machine/SerialBridge/serial_bridge.hpp"


#include <sys/select.h>
#include <arpa/inet.h>
#include <cerrno>
#include <chrono>
#include <cstdint>
#include <stdexcept>
#include <sys/socket.h>
#include <thread>
#include <unistd.h>

namespace terminal {
namespace {
constexpr std::uint16_t PORT = 8765; // на самом деле может даже не плохо превратить это переменную в конфиге или флаг
constexpr auto POLL_DELAY = std::chrono::milliseconds(2);// я не знаю хорошее ли это идея но нужно будет проверить. 
}

SerialBridge::SerialBridge(altair::s100::UARTCard& uart) noexcept 
    : uart_(uart) {} // еще не когда не видел чтобы так писали функцию

// если так подумать это сервер которые принемает ввод и отправляет вывод через порт в uart
void SerialBridge::run(const std::atomic<bool>& stopRequested) {
    const int server = ::socket(AF_INET, SOCK_STREAM, 0);
    if (server < 0) {
        throw std::runtime_error("teletyper socket creation failed");
    }
    const int reuse = 1;
    ::setsockopt(server, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    address.sin_port = htons(PORT);
    if (::bind(server, reinterpret_cast<sockaddr*>(&address), sizeof(address)) < 0 ||
        ::listen(server, 1) < 0) {
        ::close(server);
        throw std::runtime_error("teletyper cannot listen on 127.0.0.1:8765");
    }

    while (!stopRequested.load()) {
        fd_set readSet;
        FD_ZERO(&readSet);
        FD_SET(server, &readSet);
        timeval timeout{0, 100000};
        const int ready = ::select(server + 1, &readSet, nullptr, nullptr, &timeout);
        if (ready <= 0) {
            continue;
        }

        const int client = ::accept(server, nullptr, nullptr);
        if (client < 0) {
            continue;
        }
        timeval clientTimeout{0, 100000};
        ::setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, &clientTimeout, sizeof(clientTimeout));
        
        std::uint8_t input[1024]; //  количество ввода ограниченно но я думаю что одновременно столько ни кто не будет вводить 
        while (!stopRequested.load()) {
            const ssize_t count = ::recv(client, input, sizeof(input), 0);
            if (count > 0) {
                for (ssize_t i = 0; i < count; ++i) {
                    uart_.receiveByte(input[i]);// тоесть как я говорил мы отправляем потом в uart
                }
            } else if (count == 0) {
                break;
            } else if (errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR) {
                break;
            }

            std::uint8_t output[1024];// и столько же не больше отправляем. это я думаю может стать горлошком бутылки 
            std::size_t length = 0;
            std::uint8_t byte;
            while (length < sizeof(output) && uart_.transmittedByte(byte)) { //  а также принимает из  uart и отпровляем пользователю в терминал 
                output[length++] = byte;
            }
            if (length) {
                std::size_t sent = 0;
                while (sent < length) {
                    const ssize_t countSent = ::send(client, output + sent, length - sent, MSG_NOSIGNAL);
                    if (countSent <= 0) {
                        break;
                    }
                    sent += static_cast<std::size_t>(countSent);
                }
                if (sent != length) {
                    break;
                }
            }
            if (count < 0) {
                std::this_thread::sleep_for(POLL_DELAY);
            }
        }
        ::close(client);
    }
    ::close(server);
}

} // namespace terminal
