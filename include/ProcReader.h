#pragma once

#include <vector>
#include <string>
#include "Process.h"

struct SystemCpuStats {
    std::string name;
    unsigned long long user;
    unsigned long long nice;
    unsigned long long system;
    unsigned long long idle;
    unsigned long long iowait;
    unsigned long long irq;
    unsigned long long softirq;
    unsigned long long steal;

    unsigned long long getTotal() const;
    unsigned long long getIdleTime() const;
};

struct SystemMemoryStats {
    long memTotal;
    long memFree;
    long buffers;
    long cached;
    long memAvailable;
};

struct SystemNetworkStats {
    long long rxBytes;
    long long txBytes;
};

struct SystemDiskStats {
    long long readBytes;
    long long writeBytes;
};

class ProcReader {
public:
    static std::vector<SystemCpuStats> readCpuStats();

    static SystemMemoryStats readMemoryStats();

    static SystemNetworkStats readNetworkStats();

    static SystemDiskStats readDiskStats();

    static std::vector<Process> readProcesses();

private:
    static Process readProcessStatus(int pid);
};