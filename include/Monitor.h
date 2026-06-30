#pragma once

#include <vector>
#include <thread>
#include <atomic>
#include <mutex>
#include <unordered_map>
#include "Process.h"
#include "ProcReader.h"

class Monitor {
private:
    std::vector<Process> currentProcesses;
    SystemCpuStats prevCpuStats;
    SystemCpuStats currentCpuStats;
    SystemMemoryStats currentMemStats;
    std::unordered_map<int, Process> prevProcesses;
    std::atomic<bool> running;
    int intervalSeconds;
    std::thread workerThread;
    mutable std::mutex dataMutex;

    double globalCpuUsage;

    void backgroundTask();
    void calculateCpuUsages();

public:
    Monitor(int interval = 1);
    ~Monitor();

    void start();
    void stop();

    std::vector<Process> getProcesses() const;
    double getGlobalCpuUsage() const;
    SystemMemoryStats getMemoryStats() const;
};