#ifndef CLIENT_NETWORK_H
#define CLIENT_NETWORK_H

#include "client_protocol.h"
#include "messages.h"
#include "outgoing_command.h"
#include "receiver.h"
#include "sender.h"

class ClientNetwork {
private:
    ClientProtocol protocol;

    // Capaz tener una clase de coneccion en network que tenga todo esto y solo nos diga si se
    // conecto o no(?) Por mientras esto
    // TODO: un template para cada queue q sea Queue<T>
    // Un solo canal de salida: el SenderThread es el unico que escribe el
    // socket, asi que todo lo que va al server pasa por aca y el variant dice
    // que es cada cosa.
    Queue<OutgoingCommand> send_queue;
    Queue<WorldSnapshot> receive_queue;
    Queue<Inventory> inventory_queue;

    SenderThread sender;
    ReceiverThread receiver;

public:
    ClientNetwork(const char* hostname, const char* servername);


    void start();
    void stop();

    WorldList list_worlds();
    GameList list_games();

    JoinResponse create_game(const CreateGame& command);
    JoinResponse join_game(const JoinGame& command);

    void send_command_move(const MoveInput& command);
    void send_action(const Action& action);
    bool try_pop_game_state(WorldSnapshot& state);
    bool try_pop_inventory(Inventory& inventory);
};

#endif
