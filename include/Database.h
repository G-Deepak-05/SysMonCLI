#pragma once
#include <sqlite3.h>
#include <string>
#include <vector>
#include "json.hpp"

class Database {
private:
    sqlite3* db;
    std::string dbPath;
public:
    Database(const std::string& path);
    ~Database();
    
    bool init();
    void insertMetrics(double cpu, double memUsed, double netRx, double netTx, double diskRead, double diskWrite);
    nlohmann::json getHistory(int limit);
};
