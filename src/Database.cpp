#include "Database.h"
#include <iostream>
#include <algorithm>

Database::Database(const std::string& path) : db(nullptr), dbPath(path) {}

Database::~Database() {
    if (db) sqlite3_close(db);
}

bool Database::init() {
    if (sqlite3_open(dbPath.c_str(), &db) != SQLITE_OK) {
        std::cerr << "Failed to open DB: " << sqlite3_errmsg(db) << std::endl;
        return false;
    }
    
    const char* sql = "CREATE TABLE IF NOT EXISTS metrics ("
                      "id INTEGER PRIMARY KEY AUTOINCREMENT,"
                      "timestamp DATETIME DEFAULT CURRENT_TIMESTAMP,"
                      "cpu REAL,"
                      "mem_used REAL,"
                      "net_rx REAL,"
                      "net_tx REAL,"
                      "disk_read REAL,"
                      "disk_write REAL);";
                      
    char* errMsg = nullptr;
    if (sqlite3_exec(db, sql, nullptr, nullptr, &errMsg) != SQLITE_OK) {
        std::cerr << "Failed to create table: " << errMsg << std::endl;
        sqlite3_free(errMsg);
        return false;
    }
    return true;
}

void Database::insertMetrics(double cpu, double memUsed, double netRx, double netTx, double diskRead, double diskWrite) {
    if (!db) return;
    
    std::string sql = "INSERT INTO metrics (cpu, mem_used, net_rx, net_tx, disk_read, disk_write) VALUES (" +
                      std::to_string(cpu) + ", " +
                      std::to_string(memUsed) + ", " +
                      std::to_string(netRx) + ", " +
                      std::to_string(netTx) + ", " +
                      std::to_string(diskRead) + ", " +
                      std::to_string(diskWrite) + ");";
                      
    char* errMsg = nullptr;
    if (sqlite3_exec(db, sql.c_str(), nullptr, nullptr, &errMsg) != SQLITE_OK) {
        std::cerr << "Insert failed: " << errMsg << std::endl;
        sqlite3_free(errMsg);
    }
}

nlohmann::json Database::getHistory(int limit) {
    nlohmann::json results = nlohmann::json::array();
    if (!db) return results;
    
    std::string sql = "SELECT time(timestamp, 'localtime'), cpu, mem_used, net_rx, net_tx, disk_read, disk_write FROM metrics ORDER BY id DESC LIMIT " + std::to_string(limit) + ";";
    
    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            nlohmann::json row;
            const unsigned char* timeText = sqlite3_column_text(stmt, 0);
            if (timeText) {
                row["time"] = reinterpret_cast<const char*>(timeText);
            } else {
                row["time"] = "";
            }
            row["cpu"] = sqlite3_column_double(stmt, 1);
            row["mem_used"] = sqlite3_column_double(stmt, 2);
            row["net_rx"] = sqlite3_column_double(stmt, 3);
            row["net_tx"] = sqlite3_column_double(stmt, 4);
            row["disk_read"] = sqlite3_column_double(stmt, 5);
            row["disk_write"] = sqlite3_column_double(stmt, 6);
            results.push_back(row);
        }
        sqlite3_finalize(stmt);
    }
    
    std::reverse(results.begin(), results.end());
    return results;
}
