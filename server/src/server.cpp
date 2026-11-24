#include "server.h"

#include <iostream>
#include <utility>

ServerApp::ServerApp(const char* servname, const std::string& maps_dir,
                     const std::string& saves_dir, GameConfig game_config):
        maps(maps_dir),
        saves(std::make_shared<SaveRepository>(saves_dir)),
        config(std::move(game_config)),
        users(),
        monitor(),
        lobby(maps, saves, monitor, users, config),
        acceptor(servname, lobby) {}

void ServerApp::start() {
    lobby.start();
    acceptor.start();
}

void ServerApp::stop() { acceptor.stop(); }

void ServerApp::join() {
    acceptor.join();
    lobby.stop();
    lobby.join();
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
