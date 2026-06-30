#pragma once

#include <vector>
#include <string>
#include "Process.h"
#include "ProcReader.h"

class Reporter {
public:
    static void clearScreen();

    static void printHeader();

    static void printSystemStats(double cpuUsage, const SystemMemoryStats& memStats);

    static void printProcessList(const std::vector<Process>& processes, int limit = 20);

    static void printFooter();
private:
    static std::string formatBytes(long kb);
};