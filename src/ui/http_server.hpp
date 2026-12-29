#pragma once

#include "app/manager.hpp"

class HttpServer {
public:
    explicit HttpServer(AppManager &app, int port = 8080);
    bool start();

private:
    AppManager &app_;
    int port_;
};
