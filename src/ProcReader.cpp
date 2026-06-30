#include "ProcReader.h"
#include <fstream>
#include <sstream>
#include <filesystem>
#include <iostream>
#include <algorithm>

namespace fs = std::filesystem;

unsigned long long SystemCpuStats::getTotal() const {
    return user + nice + system + idle + iowait + irq + softirq + steal;
}

unsigned long long SystemCpuStats::getIdleTime() const {
    return idle + iowait;
}

SystemCpuStats ProcReader::readCpuStats() {
    SystemCpuStats stats = {0, 0, 0, 0, 0, 0, 0, 0};
    std::ifstream file("/proc/stat");
    if (file.is_open()) {
        std::string line;
        if (std::getline(file, line)) {
            std::istringstream iss(line);
            std::string cpuLabel;
            iss >> cpuLabel >> stats.user >> stats.nice >> stats.system
                >> stats.idle >> stats.iowait >> stats.irq >> stats.softirq >> stats.steal;
        }
    }
    return stats;
}

SystemMemoryStats ProcReader::readMemoryStats() {
    SystemMemoryStats stats = {0, 0, 0, 0, 0};
    std::ifstream file("/proc/meminfo");
    if (file.is_open()) {
        std::string line;
        while (std::getline(file, line)) {
            std::istringstream iss(line);
            std::string key;
            long value;
            std::string unit;
            iss >> key >> value >> unit;
            if (key == "MemTotal:") stats.memTotal = value;
            else if (key == "MemFree:") stats.memFree = value;
            else if (key == "Buffers:") stats.buffers = value;
            else if (key == "Cached:") stats.cached = value;
            else if (key == "MemAvailable:") stats.memAvailable = value;
        }
    }
    return stats;
}

Process ProcReader::readProcessStatus(int pid) {
    Process proc(pid);
    std::string statusPath = "/proc/" + std::to_string(pid) + "/status";
    std::ifstream statusFile(statusPath);
    if (statusFile.is_open()) {
        std::string line;
        while (std::getline(statusFile, line)) {
            std::istringstream iss(line);
            std::string key;
            iss >> key;
            if (key == "Name:") {
                std::string name;
                iss >> name;
                proc.setName(name);
            } else if (key == "State:") {
                char state;
                iss >> state;
                proc.setState(state);
            } else if (key == "VmRSS:") {
                long memory;
                iss >> memory;
                proc.setMemory(memory);
            } else if (key == "Threads:") {
                int threads;
                iss >> threads;
                proc.setThreads(threads);
            } else if (key == "Uid:") {
                int uid;
                iss >> uid;
                proc.setUid(uid);
            } else if (key == "PPid:") {
                int ppid;
                iss >> ppid;
                proc.setPpid(ppid);
            }
        }
    }

    std::string cmdPath = "/proc/" + std::to_string(pid) + "/cmdline";
    std::ifstream cmdFile(cmdPath);
    if (cmdFile.is_open()) {
        std::string cmd;
        std::getline(cmdFile, cmd);
        for (char& c : cmd) {
            if (c == '\0') c = ' ';
        }
        if (!cmd.empty() && cmd.back() == ' ') {
            cmd.pop_back();
        }
        proc.setCommand(cmd);
    }
    std::string statPath = "/proc/" + std::to_string(pid) + "/stat";
    std::ifstream statFile(statPath);
    if (statFile.is_open()) {
        std::string line;
        if (std::getline(statFile, line)) {
            std::istringstream iss(line);
            std::string token;
            int col = 1;
            unsigned long long utime = 0, stime = 0, starttime = 0;
            while (iss >> token) {
                if (col == 14) utime = std::stoull(token);
                else if (col == 15) stime = std::stoull(token);
                else if (col == 22) {
                    starttime = std::stoull(token);
                    break;
                }
                col++;
            }
            proc.setTimes(utime, stime, starttime);
        }
    }

    return proc;
}

std::vector<Process> ProcReader::readProcesses() {
    std::vector<Process> processes;
    std::string path = "/proc";
    if (fs::exists(path) && fs::is_directory(path)) {
        for (const auto& entry : fs::directory_iterator(path)) {
            if (entry.is_directory()) {
                std::string dirname = entry.path().filename().string();
                bool isNumeric = !dirname.empty() && std::all_of(dirname.begin(), dirname.end(), ::isdigit);
                if (isNumeric) {
                    int pid = std::stoi(dirname);
                    Process proc = readProcessStatus(pid);
                    processes.push_back(proc);
                }
            }
        }
    }
    return processes;
}