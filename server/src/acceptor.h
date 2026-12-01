#ifndef ACCEPTOR_H
#define ACCEPTOR_H

#include <cstdint>

#include "../../common/socket.h"
#include "../../common/thread.h"

class LobbyManager;

// Acepta conexiones entrantes y las deriva al LobbyManager.
class Acceptor: public Thread {
public:
    Acceptor(const char* servname, LobbyManager& lobby);

    virtual void run() override;
    virtual void stop() override;

    Acceptor(const Acceptor&) = delete;
    Acceptor& operator=(const Acceptor&) = delete;

private:
    Socket listening_socket;
    LobbyManager& lobby;
    uint32_t next_client_id;
};

#endif  // ACCEPTOR_H
