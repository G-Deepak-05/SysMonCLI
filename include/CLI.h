#pragma once

#include "Monitor.h"
#include <string>

enum class SortMode {
    CPU,
    MEM,
    PID,
    NAME
};

class CLI {
private:
    Monitor& monitor;
    SortMode currentSort;
    std::string currentFilter;

    void printState();
    bool processCommand(const std::string& cmdLine);

public:
    CLI(Monitor& m);
    void run();
};