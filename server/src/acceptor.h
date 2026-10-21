#ifndef ACCEPTOR_H
#define ACCEPTOR_H

#include <cstdint>

#include "../../common/socket.h"
#include "../../common/thread.h"
#include "matches_monitor.h"

// Acepta conexiones entrantes y las deriva al monitor de partidas (el
// lobby), pasandole el socket del peer y un id asignado incrementalmente.
//
// Recien cuando el cliente manda CREATE_GAME/JOIN_GAME el lobby lo asigna
// a un match; hasta ahi esta en el lobby y solo escucha su handshake.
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
