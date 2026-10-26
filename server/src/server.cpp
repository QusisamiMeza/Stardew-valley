#include "server.h"

#include <iostream>

ServerApp::ServerApp(const char* servname, const std::string& maps_dir):
        maps(maps_dir), monitor(maps), acceptor(servname, monitor) {}

void ServerApp::start() {
    monitor.start();
    acceptor.start();
}

void ServerApp::stop() { acceptor.stop(); }

void ServerApp::join() {
    acceptor.join();

    // Apagar y unir el lobby y todas las matches una vez que no entran mas
    // clientes.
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
