#include "Process.h"
#include <iostream>

Process::Process(int pid)
    : pid(pid), name(""), state('R'), memory(0), threads(0), cpu_usage(0.0), command(""), uid(0), ppid(0),
      utime(0), stime(0), starttime(0) {}

int Process::getPid() const { return pid; }
std::string Process::getName() const { return name; }
char Process::getState() const { return state; }
long Process::getMemory() const { return memory; }
int Process::getThreads() const { return threads; }
double Process::getCpuUsage() const { return cpu_usage; }
std::string Process::getCommand() const { return command; }
int Process::getUid() const { return uid; }
int Process::getPpid() const { return ppid; }

unsigned long long Process::getUtime() const { return utime; }
unsigned long long Process::getStime() const { return stime; }

void Process::setName(const std::string& n) { name = n; }
void Process::setState(char s) { state = s; }
void Process::setMemory(long m) { memory = m; }
void Process::setThreads(int t) { threads = t; }
void Process::setCpuUsage(double c) { cpu_usage = c; }
void Process::setCommand(const std::string& cmd) { command = cmd; }
void Process::setUid(int u) { uid = u; }
void Process::setPpid(int p) { ppid = p; }

void Process::setTimes(unsigned long long u, unsigned long long s, unsigned long long start) {
    utime = u;
    stime = s;
    starttime = start;
}

void Process::update(const Process& updatedProc) {
    this->name = updatedProc.name;
    this->state = updatedProc.state;
    this->memory = updatedProc.memory;
    this->threads = updatedProc.threads;
    this->cpu_usage = updatedProc.cpu_usage;
    this->command = updatedProc.command;
    this->uid = updatedProc.uid;
    this->ppid = updatedProc.ppid;
    this->utime = updatedProc.utime;
    this->stime = updatedProc.stime;
    this->starttime = updatedProc.starttime;
}

void Process::print() const {
    std::cout << "PID: " << pid << ", Name: " << name << ", State: " << state
              << ", Mem: " << memory << " KB, Threads: " << threads
              << ", CPU: " << cpu_usage << "%, Cmd: " << command << std::endl;
}