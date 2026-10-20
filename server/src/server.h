#ifndef SERVER_H
#define SERVER_H

#include "acceptor.h"
#include "matches_monitor.h"

// Aplicacion del servidor: une el acceptor (que deriva conexiones al monitor)
// con el monitor de partidas (que corre el game loop de cada partida).
//
// start() no bloquea; run() arranca todo, espera a que el operador escriba
// 'q' por stdin y despues apaga ordenadamente.
class ServerApp {
public:
    explicit ServerApp(const char* servname);

    int run();

    void start();
    void stop();
    void join();

    ServerApp(const ServerApp&) = delete;
    ServerApp& operator=(const ServerApp&) = delete;

private:
    MatchesMonitor monitor;
    Acceptor acceptor;
};

#endif // SERVER_H
