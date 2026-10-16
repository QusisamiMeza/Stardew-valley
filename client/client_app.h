#ifndef CLIENT_APP_H
#define CLIENT_APP_H

#include "network/client_network.h"


class ClientApp {
public:

    explicit ClientApp(const char* hostname, const char* servername);

    int run();

private:

    ClientNetwork network;

};

#endif