#include "Reporter.h"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <algorithm>

void Reporter::clearScreen() {
    std::cout << "\033[2J\033[1;1H";
}

void Reporter::printHeader() {
    std::cout << "========================================\n";
    std::cout << "SysMonCLI v1.0\n";
    std::cout << "========================================\n";
}

std::string Reporter::formatBytes(long kb) {
    double bytes = kb * 1024.0;
    const char* suffixes[] = {"B", "KB", "MB", "GB", "TB"};
    int s = 0;
    while (bytes >= 1024.0 && s < 4) {
        bytes /= 1024.0;
        s++;
    }
    std::ostringstream out;
    out << std::fixed << std::setprecision(1) << bytes << suffixes[s];
    return out.str();
}

void Reporter::printSystemStats(double cpuUsage, const SystemMemoryStats& memStats) {
    std::cout << "CPU Usage : " << std::fixed << std::setprecision(1) << cpuUsage << " %\n\n";

    long usedMem = memStats.memTotal - memStats.memAvailable;
    if (memStats.memAvailable == 0) {
        usedMem = memStats.memTotal - memStats.memFree - memStats.buffers - memStats.cached;
    }
    long freeMem = memStats.memTotal - usedMem;
    std::cout << "Memory\n";
    std::cout << "Total : " << formatBytes(memStats.memTotal) << "\n";
    std::cout << "Used  : " << formatBytes(usedMem) << "\n";
    std::cout << "Free  : " << formatBytes(freeMem) << "\n";
    std::cout << "========================================\n";
}

void Reporter::printProcessList(const std::vector<Process>& processes, int limit) {
    std::cout << std::left << std::setw(8) << "PID"
              << std::setw(20) << "NAME"
              << std::setw(10) << "CPU"
              << std::setw(12) << "MEM" << "\n";

    int count = 0;
    for (const auto& p : processes) {
        if (count >= limit) break;
        std::string name = p.getName();
        if (name.length() > 18) {
            name = name.substr(0, 15) + "...";
        }
        std::ostringstream cpuStream;
        cpuStream << std::fixed << std::setprecision(1) << p.getCpuUsage() << "%";
        std::cout << std::left << std::setw(8) << p.getPid()
                  << std::setw(20) << name
                  << std::setw(10) << cpuStream.str()
                  << std::setw(12) << formatBytes(p.getMemory()) << "\n";
        count++;
    }
    std::cout << "========================================\n";
}

void Reporter::printFooter() {
    std::cout << "Commands:\n";
    std::cout << "sort cpu | sort mem | sort pid | sort name\n";
    std::cout << "filter <name> | clear | refresh | quit\n";
    std::cout << "> " << std::flush;
}