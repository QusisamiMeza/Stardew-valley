#include "server.h"

#include <iostream>

ServerApp::ServerApp(const char* servname): monitor(), acceptor(servname, monitor) {}

void ServerApp::start() {
    monitor.get_default_match()->start();
    acceptor.start();
}

void ServerApp::stop() { acceptor.stop(); }

void ServerApp::join() {
    acceptor.join();

    // Apagar y unir todos las matches una vez que no entran mas clientes.
    monitor.stop_all();
    monitor.join_all();
}

int ServerApp::run() {
    start();

    char input;
    while (std::cin.get(input) && input != 'q') {}

    stop();
    join();
    return 0;
}
