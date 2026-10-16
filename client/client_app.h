#ifndef CLIENT_APP_H
#define CLIENT_APP_H

#include "../common/protocol/client_protocol.h"
#include "../common/protocol/messages.h"
#include "network/receiver.h"
#include "network/sender.h"


class ClientApp {
public:

    explicit ClientApp(const char* hostname, const char* servername);

    int run();

private:

    //Capaz tener una clase de coneccion en network que tenga todo esto y solo nos diga si se conecto o no(?) Por mientras esto
    //TODO: un template para cada queue q sea Queue<T>
    Queue<MoveInput> send_queue; //por ahora solo este para hacer lo del muñeco
    Queue<WorldSnapshot> receive_queue;

    ClientProtocol protocol;
    SenderThread sender;
    ReceiverThread receiver;

};

#endif