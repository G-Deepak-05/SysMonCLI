#include "Server.h"
#include "json.hpp"
#include <iostream>
#include <signal.h>

using json = nlohmann::json;

Server::Server(Monitor& m, int port, Database* db) : monitor(m), port(port), db(db) {
    setupRoutes();
}

void Server::setCorsHeaders(httplib::Response& res) {
    res.set_header("Access-Control-Allow-Origin", "*");
    res.set_header("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
    res.set_header("Access-Control-Allow-Headers", "Content-Type");
}

void Server::setupRoutes() {
    // Handle OPTIONS for CORS preflight
    srv.Options(".*", [this](const httplib::Request&, httplib::Response& res) {
        setCorsHeaders(res);
        res.status = 200;
    });

    // Endpoint for overall system stats
    srv.Get("/api/system", [this](const httplib::Request&, httplib::Response& res) {
        setCorsHeaders(res);
        
        SystemMemoryStats mem = monitor.getMemoryStats();
        
        long usedMem = mem.memTotal - mem.memAvailable;
        if (mem.memAvailable == 0) {
            usedMem = mem.memTotal - mem.memFree - mem.buffers - mem.cached;
        }

        json j;
        j["cpu_usage"] = monitor.getGlobalCpuUsage();
        j["core_usages"] = monitor.getCoreUsages();
        j["memory"] = {
            {"total", mem.memTotal},
            {"used", usedMem},
            {"free", mem.memTotal - usedMem}
        };
        j["network"] = {
            {"rx_rate", monitor.getNetRxRate()},
            {"tx_rate", monitor.getNetTxRate()}
        };
        j["disk"] = {
            {"read_rate", monitor.getDiskReadRate()},
            {"write_rate", monitor.getDiskWriteRate()}
        };
        
        res.set_content(j.dump(), "application/json");
    });

    // Endpoint to kill a process
    srv.Post("/api/kill", [this](const httplib::Request& req, httplib::Response& res) {
        setCorsHeaders(res);
        try {
            auto body = json::parse(req.body);
            if (body.contains("pid")) {
                int pid = body["pid"];
                if (kill(pid, SIGTERM) == 0) {
                    res.set_content(json({{"status", "success"}}).dump(), "application/json");
                } else {
                    res.status = 500;
                    res.set_content(json({{"error", "Failed to terminate process"}}).dump(), "application/json");
                }
            } else {
                res.status = 400;
                res.set_content(json({{"error", "Missing pid in request body"}}).dump(), "application/json");
            }
        } catch (...) {
            res.status = 400;
            res.set_content(json({{"error", "Invalid JSON"}}).dump(), "application/json");
        }
    });

    // Endpoint for history
    srv.Get("/api/history", [this](const httplib::Request& req, httplib::Response& res) {
        setCorsHeaders(res);
        if (db) {
            int limit = 60; // Default 1 minute
            if (req.has_param("limit")) {
                limit = std::stoi(req.get_param_value("limit"));
            }
            json history = db->getHistory(limit);
            res.set_content(history.dump(), "application/json");
        } else {
            res.status = 500;
            res.set_content(json({{"error", "Database not available"}}).dump(), "application/json");
        }
    });

    // Endpoint for process list
    srv.Get("/api/processes", [this](const httplib::Request&, httplib::Response& res) {
        setCorsHeaders(res);
        
        std::vector<Process> procs = monitor.getProcesses();
        json j = json::array();
        
        for (const auto& p : procs) {
            j.push_back({
                {"pid", p.getPid()},
                {"name", p.getName()},
                {"cpu", p.getCpuUsage()},
                {"memory", p.getMemory()},
                {"threads", p.getThreads()},
                {"state", std::string(1, p.getState())},
                {"command", p.getCommand()}
            });
        }
        
        res.set_content(j.dump(), "application/json");
    });
}

void Server::run() {
    std::cout << "Starting SysMon REST API on port " << port << "...\n";
    srv.listen("0.0.0.0", port);
}
