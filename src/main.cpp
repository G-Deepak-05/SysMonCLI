#include "Monitor.h"
#include "CLI.h"
#include <iostream>
#include <string>
#include <stdexcept>

int main(int argc, char* argv[]) {
    int interval = 1;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--interval" && i + 1 < argc) {
            try {
                interval = std::stoi(argv[i + 1]);
            } catch (const std::invalid_argument& e) {
                std::cerr << "Invalid interval value. Defaulting to 1 second.\n";
            }
            i++;
        }
    }

    Monitor monitor(interval);
    monitor.start();

    CLI cli(monitor);
    cli.run();

    monitor.stop();
    std::cout << "\033[2J\033[1;1H";
    return 0;
}