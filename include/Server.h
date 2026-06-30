#pragma once

#include "Monitor.h"
#include "httplib.h"
#include "Database.h"

class Server {
private:
    Monitor& monitor;
    Database* db;
    httplib::Server srv;
    int port;

    void setupRoutes();
    
    // Enable CORS for local React development
    void setCorsHeaders(httplib::Response& res);

public:
    Server(Monitor& m, int port = 8080, Database* db = nullptr);
    
    void run();
};
