#ifndef SERVER_H
#define SERVER_H

#include <memory>
#include <string>

#include "persistence/save_repository.h"

#include "acceptor.h"
#include "game_config.h"
#include "lobby_manager.h"
#include "map_registry.h"
#include "matches_monitor.h"
#include "users_monitor.h"

// Server: une el acceptor con el lobby y el monitor de partidas.
class ServerApp {
public:
    // `maps_dir` es el directorio de archivos .toml que carga el registry.
    // `saves_dir` vacio desactiva la persistencia.
    ServerApp(const char* servname, const std::string& maps_dir, const std::string& saves_dir = "",
              GameConfig game_config = {});

    int run();

    void start();
    void stop();
    void join();

    ServerApp(const ServerApp&) = delete;
    ServerApp& operator=(const ServerApp&) = delete;

private:
    MapRegistry maps;
    std::shared_ptr<SaveRepository> saves;
    GameConfig config;
    UsersMonitor users;
    MatchesMonitor monitor;
    LobbyManager lobby;
    Acceptor acceptor;
};

#endif  // SERVER_H
