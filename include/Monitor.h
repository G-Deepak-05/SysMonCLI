#pragma once

#include <vector>
#include <thread>
#include <atomic>
#include <mutex>
#include <unordered_map>
#include "Process.h"
#include "ProcReader.h"
#include "Database.h"

class Monitor {
private:
    std::vector<Process> currentProcesses;
    std::vector<SystemCpuStats> prevCpuStats;
    std::vector<SystemCpuStats> currentCpuStats;
    SystemMemoryStats currentMemStats;
    std::unordered_map<int, Process> prevProcesses;
    std::atomic<bool> running;
    int intervalSeconds;
    std::thread workerThread;
    mutable std::mutex dataMutex;

    double globalCpuUsage;
    std::vector<double> coreUsages;
    SystemNetworkStats prevNetStats;
    SystemDiskStats prevDiskStats;
    double netRxRate; // bytes/sec
    double netTxRate; // bytes/sec
    double diskReadRate; // bytes/sec
    double diskWriteRate; // bytes/sec
    Database* db;

    void backgroundTask();
    void calculateCpuUsages();

public:
    Monitor(int interval = 1, Database* db = nullptr);
    ~Monitor();

    void start();
    void stop();

    std::vector<Process> getProcesses() const;
    double getGlobalCpuUsage() const;
    std::vector<double> getCoreUsages() const;
    SystemMemoryStats getMemoryStats() const;
    
    double getNetRxRate() const;
    double getNetTxRate() const;
    double getDiskReadRate() const;
    double getDiskWriteRate() const;
};