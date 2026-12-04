#include "hardware/machine.hpp"

#include <iostream>

int main()
{
    try {
        homecomputer::Machine machine;
        machine.powerOn();

        std::cout << "8080 Home Computer v0.1\n";
        machine.run(10);

        machine.powerOff();
    } catch (const std::exception& error) {
        std::cerr << "Fatal error: " << error.what() << '\n';
        return 1;
    }

    return 0;
}
