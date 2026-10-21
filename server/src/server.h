#ifndef SERVER_H
#define SERVER_H

#include <string>

#include "acceptor.h"
#include "map_registry.h"
#include "matches_monitor.h"

// Aplicacion del servidor: une el acceptor (que deriva conexiones al monitor)
// con el monitor de partidas (que corre el game loop de cada partida).
class ServerApp {
public:
    // `maps_dir` es el directorio de archivos .toml que carga el registry.
    ServerApp(const char* servname, const std::string& maps_dir);

    int run();

    void start();
    void stop();
    void join();

    ServerApp(const ServerApp&) = delete;
    ServerApp& operator=(const ServerApp&) = delete;

private:
    MapRegistry maps;
    MatchesMonitor monitor;
    Acceptor acceptor;
};

#endif  // SERVER_H
