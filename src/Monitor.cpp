#include "Monitor.h"
#include <chrono>

Monitor::Monitor(int interval) : running(false), intervalSeconds(interval), globalCpuUsage(0.0) {
    prevCpuStats = ProcReader::readCpuStats();
}

Monitor::~Monitor() {
    stop();
}

void Monitor::start() {
    if (!running) {
        running = true;
        workerThread = std::thread(&Monitor::backgroundTask, this);
    }
}

void Monitor::stop() {
    if (running) {
        running = false;
        if (workerThread.joinable()) {
            workerThread.join();
        }
    }
}

void Monitor::calculateCpuUsages() {
    unsigned long long prevTotal = prevCpuStats.getTotal();
    unsigned long long prevIdle = prevCpuStats.getIdleTime();
    unsigned long long currTotal = currentCpuStats.getTotal();
    unsigned long long currIdle = currentCpuStats.getIdleTime();

    unsigned long long totalDiff = currTotal - prevTotal;
    unsigned long long idleDiff = currIdle - prevIdle;
    if (totalDiff > 0) {
        globalCpuUsage = 100.0 * (totalDiff - idleDiff) / totalDiff;
    } else {
        globalCpuUsage = 0.0;
    }
    for (auto& proc : currentProcesses) {
        auto it = prevProcesses.find(proc.getPid());
        if (it != prevProcesses.end()) {
            unsigned long long procTotalPrev = it->second.getUtime() + it->second.getStime();
            unsigned long long procTotalCurr = proc.getUtime() + proc.getStime();
            if (procTotalCurr >= procTotalPrev) {
                unsigned long long procDiff = procTotalCurr - procTotalPrev;
                if (totalDiff > 0) {
                    double usage = 100.0 * static_cast<double>(procDiff) / static_cast<double>(totalDiff);
                    proc.setCpuUsage(usage);
                }
            }
        }
    }
}

void Monitor::backgroundTask() {
    while (running) {
        SystemCpuStats newCpu = ProcReader::readCpuStats();
        SystemMemoryStats newMem = ProcReader::readMemoryStats();
        std::vector<Process> newProcs = ProcReader::readProcesses();

        {
            std::lock_guard<std::mutex> lock(dataMutex);
            currentCpuStats = newCpu;
            currentMemStats = newMem;
            currentProcesses = newProcs;
            calculateCpuUsages();
            prevCpuStats = currentCpuStats;
            prevProcesses.clear();
            for (const auto& p : currentProcesses) {
                prevProcesses.insert_or_assign(p.getPid(), p);
            }
        }

        for (int i = 0; i < intervalSeconds * 10 && running; ++i) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
    }
}

std::vector<Process> Monitor::getProcesses() const {
    std::lock_guard<std::mutex> lock(dataMutex);
    return currentProcesses;
}

double Monitor::getGlobalCpuUsage() const {
    std::lock_guard<std::mutex> lock(dataMutex);
    return globalCpuUsage;
}

SystemMemoryStats Monitor::getMemoryStats() const {
    std::lock_guard<std::mutex> lock(dataMutex);
    return currentMemStats;
}