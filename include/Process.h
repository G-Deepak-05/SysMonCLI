#pragma once

#include <string>

class Process {
private:
    int pid;
    std::string name;
    char state;
    long memory;
    int threads;
    double cpu_usage;
    std::string command;
    int uid;
    int ppid;
    unsigned long long utime;
    unsigned long long stime;
    unsigned long long starttime;

public:
    Process(int pid);

    int getPid() const;
    std::string getName() const;
    char getState() const;
    long getMemory() const;
    int getThreads() const;
    double getCpuUsage() const;
    std::string getCommand() const;
    int getUid() const;
    int getPpid() const;
    unsigned long long getUtime() const;
    unsigned long long getStime() const;

    void setName(const std::string& n);
    void setState(char s);
    void setMemory(long m);
    void setThreads(int t);
    void setCpuUsage(double c);
    void setCommand(const std::string& cmd);
    void setUid(int u);
    void setPpid(int p);
    void setTimes(unsigned long long u, unsigned long long s, unsigned long long start);

    void update(const Process& updatedProc);
    void print() const;
};