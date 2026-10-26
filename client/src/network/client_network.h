#ifndef CLIENT_NETWORK_H
#define CLIENT_NETWORK_H

#include "client_protocol.h"
#include "messages.h"
#include "receiver.h"
#include "sender.h"

class ClientNetwork {
private:
    ClientProtocol protocol;

    // Capaz tener una clase de coneccion en network que tenga todo esto y solo nos diga si se
    // conecto o no(?) Por mientras esto
    // TODO: un template para cada queue q sea Queue<T>
    Queue<MoveInput> send_queue;  // por ahora solo este para hacer lo del muñeco
    Queue<WorldSnapshot> receive_queue;

    SenderThread sender;
    ReceiverThread receiver;

public:
    ClientNetwork(const char* hostname, const char* servername);

    void start();
    void stop();

    JoinResponse create_game(const CreateGame& command);
    JoinResponse join_game(const JoinGame& command);

    void send_command_move(const MoveInput& command);
    bool try_pop_game_state(WorldSnapshot& state);
};

#endif
