#include "Monitor.h"
#include "Server.h"
#include "Database.h"
#include <iostream>
#include <thread>
#include <memory>

int main() {
    std::cout << "Starting SysMonCLI Backend Server..." << std::endl;

    Database db("sysmon.db");
    if (!db.init()) {
        std::cerr << "Warning: Failed to initialize SQLite database. History will not be saved." << std::endl;
    }

    // Initialize the monitor (reads /proc every 1 second)
    Monitor monitor(1, &db);
    monitor.start();

    // Initialize and start the REST API server
    Server server(monitor, 8080, &db);
    server.run();

    monitor.stop();
    
    return 0;
}