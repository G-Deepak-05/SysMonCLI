#include "Monitor.h"
#include <chrono>

Monitor::Monitor(int interval, Database* db) : running(false), intervalSeconds(interval), globalCpuUsage(0.0), db(db) {
    prevCpuStats = ProcReader::readCpuStats();
    prevNetStats = ProcReader::readNetworkStats();
    prevDiskStats = ProcReader::readDiskStats();
    netRxRate = 0; netTxRate = 0;
    diskReadRate = 0; diskWriteRate = 0;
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
    if (prevCpuStats.empty() || currentCpuStats.empty()) return;

    coreUsages.clear();
    unsigned long long mainTotalDiff = 0;
    
    for (size_t i = 0; i < currentCpuStats.size() && i < prevCpuStats.size(); ++i) {
        unsigned long long prevTotal = prevCpuStats[i].getTotal();
        unsigned long long prevIdle = prevCpuStats[i].getIdleTime();
        unsigned long long currTotal = currentCpuStats[i].getTotal();
        unsigned long long currIdle = currentCpuStats[i].getIdleTime();

        unsigned long long tDiff = currTotal - prevTotal;
        unsigned long long iDiff = currIdle - prevIdle;
        
        double usage = 0.0;
        if (tDiff > 0) usage = 100.0 * (tDiff - iDiff) / tDiff;
        
        if (i == 0) {
            globalCpuUsage = usage;
            mainTotalDiff = tDiff;
        } else {
            coreUsages.push_back(usage);
        }
    }

    for (auto& proc : currentProcesses) {
        auto it = prevProcesses.find(proc.getPid());
        if (it != prevProcesses.end()) {
            unsigned long long procTotalPrev = it->second.getUtime() + it->second.getStime();
            unsigned long long procTotalCurr = proc.getUtime() + proc.getStime();
            if (procTotalCurr >= procTotalPrev) {
                unsigned long long procDiff = procTotalCurr - procTotalPrev;
                if (mainTotalDiff > 0) {
                    double usage = 100.0 * static_cast<double>(procDiff) / static_cast<double>(mainTotalDiff);
                    proc.setCpuUsage(usage);
                }
            }
        }
    }
}

    void Monitor::backgroundTask() {
    while (running) {
        std::vector<SystemCpuStats> newCpu = ProcReader::readCpuStats();
        SystemMemoryStats newMem = ProcReader::readMemoryStats();
        SystemNetworkStats newNet = ProcReader::readNetworkStats();
        SystemDiskStats newDisk = ProcReader::readDiskStats();
        std::vector<Process> newProcs = ProcReader::readProcesses();

        {
            std::lock_guard<std::mutex> lock(dataMutex);
            currentCpuStats = newCpu;
            currentMemStats = newMem;
            currentProcesses = newProcs;
            calculateCpuUsages();
            prevCpuStats = currentCpuStats;
            
            if (newNet.rxBytes >= prevNetStats.rxBytes) {
                netRxRate = static_cast<double>(newNet.rxBytes - prevNetStats.rxBytes) / intervalSeconds;
                netTxRate = static_cast<double>(newNet.txBytes - prevNetStats.txBytes) / intervalSeconds;
            }
            if (newDisk.readBytes >= prevDiskStats.readBytes) {
                diskReadRate = static_cast<double>(newDisk.readBytes - prevDiskStats.readBytes) / intervalSeconds;
                diskWriteRate = static_cast<double>(newDisk.writeBytes - prevDiskStats.writeBytes) / intervalSeconds;
            }
            
            prevNetStats = newNet;
            prevDiskStats = newDisk;

            prevProcesses.clear();
            for (const auto& p : currentProcesses) {
                prevProcesses.insert_or_assign(p.getPid(), p);
            }
            
            if (db) {
                long usedMem = newMem.memTotal - newMem.memAvailable;
                if (newMem.memAvailable == 0) {
                    usedMem = newMem.memTotal - newMem.memFree - newMem.buffers - newMem.cached;
                }
                db->insertMetrics(globalCpuUsage, usedMem, netRxRate, netTxRate, diskReadRate, diskWriteRate);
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

std::vector<double> Monitor::getCoreUsages() const {
    std::lock_guard<std::mutex> lock(dataMutex);
    return coreUsages;
}

SystemMemoryStats Monitor::getMemoryStats() const {
    std::lock_guard<std::mutex> lock(dataMutex);
    return currentMemStats;
}

double Monitor::getNetRxRate() const { std::lock_guard<std::mutex> lock(dataMutex); return netRxRate; }
double Monitor::getNetTxRate() const { std::lock_guard<std::mutex> lock(dataMutex); return netTxRate; }
double Monitor::getDiskReadRate() const { std::lock_guard<std::mutex> lock(dataMutex); return diskReadRate; }
double Monitor::getDiskWriteRate() const { std::lock_guard<std::mutex> lock(dataMutex); return diskWriteRate; }