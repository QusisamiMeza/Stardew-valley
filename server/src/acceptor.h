#ifndef ACCEPTOR_H
#define ACCEPTOR_H

#include <cstdint>

#include "../../common/socket.h"
#include "../../common/thread.h"
#include "matches_monitor.h"

// Acepta conexiones entrantes y las deriva al monitor de partidas, pasandole
// el socket del peer y un id asignado incrementalmente.
//
// Por ahora todo cliente entra a la partida por defecto; cuando exista el
// lobby (CREATE/JOIN) el cliente primero elegira a que partida unirse.
class Acceptor : public Thread {
public:
    Acceptor(const char* servname, MatchesMonitor& monitor);

    virtual void run() override;
    virtual void stop() override;

    Acceptor(const Acceptor&) = delete;
    Acceptor& operator=(const Acceptor&) = delete;

private:
    Socket listening_socket;
    MatchesMonitor& monitor;
    uint32_t next_client_id;
};

#endif // ACCEPTOR_H
