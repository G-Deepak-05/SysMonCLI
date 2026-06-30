#include "CLI.h"
#include "Reporter.h"
#include <iostream>
#include <sstream>
#include <algorithm>
#include <poll.h>
#include <unistd.h>

CLI::CLI(Monitor& m) : monitor(m), currentSort(SortMode::CPU), currentFilter("") {}

void CLI::printState() {
    Reporter::clearScreen();
    Reporter::printHeader();
    Reporter::printSystemStats(monitor.getGlobalCpuUsage(), monitor.getMemoryStats());
    std::vector<Process> procs = monitor.getProcesses();
    if (!currentFilter.empty()) {
        std::vector<Process> filtered;
        for (const auto& p : procs) {
            std::string name = p.getName();
            std::string nameLower = name;
            std::transform(nameLower.begin(), nameLower.end(), nameLower.begin(), ::tolower);
            std::string filterLower = currentFilter;
            std::transform(filterLower.begin(), filterLower.end(), filterLower.begin(), ::tolower);
            if (nameLower.find(filterLower) != std::string::npos) {
                filtered.push_back(p);
            }
        }
        procs = filtered;
    }
    std::sort(procs.begin(), procs.end(), [this](const Process& a, const Process& b) {
        if (currentSort == SortMode::CPU) {
            return a.getCpuUsage() > b.getCpuUsage();
        } else if (currentSort == SortMode::MEM) {
            return a.getMemory() > b.getMemory();
        } else if (currentSort == SortMode::PID) {
            return a.getPid() < b.getPid();
        } else {
            return a.getName() < b.getName();
        }
    });
    Reporter::printProcessList(procs);
    if (!currentFilter.empty()) {
        std::cout << "[Active Filter: " << currentFilter << "]\n";
    }
    Reporter::printFooter();
}

bool CLI::processCommand(const std::string& cmdLine) {
    if (cmdLine.empty()) return true;
    std::istringstream iss(cmdLine);
    std::string cmd;
    iss >> cmd;
    if (cmd == "quit" || cmd == "q" || cmd == "exit") {
        return false;
    } else if (cmd == "clear") {
        currentFilter = "";
    } else if (cmd == "sort") {
        std::string target;
        iss >> target;
        if (target == "cpu") currentSort = SortMode::CPU;
        else if (target == "mem") currentSort = SortMode::MEM;
        else if (target == "pid") currentSort = SortMode::PID;
        else if (target == "name") currentSort = SortMode::NAME;
    } else if (cmd == "filter") {
        std::string target;
        iss >> target;
        currentFilter = target;
    } else if (cmd == "refresh") {
    }
    return true;
}

void CLI::run() {
    bool running = true;
    while (running) {
        printState();
        struct pollfd pfd;
        pfd.fd = STDIN_FILENO;
        pfd.events = POLLIN;
        int ret = poll(&pfd, 1, 1000);
        if (ret > 0 && (pfd.revents & POLLIN)) {
            std::string line;
            std::getline(std::cin, line);
            running = processCommand(line);
        }
    }
}