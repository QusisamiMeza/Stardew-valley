#ifndef CLIENT_APP_H
#define CLIENT_APP_H

#include "launcher/launcherresult.h"
#include "network/client_network.h"

class ClientApp {
public:
    explicit ClientApp(ClientNetwork& network);

    int run(const LauncherResult& result);

private:
    ClientNetwork& network;
};

#endif
