#ifndef SERVER_SENDER_H
#define SERVER_SENDER_H

#include "../../../common/protocol/messages/join_response.h"
#include "../../../common/protocol/messages/multiplayer_status.h"
#include "../../../common/protocol/messages/world_snapshot.h"
#include "../../../common/protocol/server_protocol.h"
#include "../../../common/queue.h"
#include "../../../common/thread.h"

#include "server_message.h"

// Thread que toma los mensajes de la queue de salida de un cliente y los
// envia por red. Es la unica via de escritura al socket de ese cliente.
class Sender: public Thread {
public:
    Sender(ServerProtocol& protocol, Queue<ServerMessage>& output_queue);

    virtual void run() override;

    Sender(const Sender&) = delete;
    Sender& operator=(const Sender&) = delete;

private:
    ServerProtocol& protocol;
    Queue<ServerMessage>& output_queue;

    // Un overload por alternativa del variant: agregar un mensaje nuevo es
    // agregar un overload, sin tocar run().
    void send_payload(const WorldSnapshot& snapshot);
    void send_payload(const JoinResponse& response);
    void send_payload(const Inventory& inventory);
    void send_payload(const GameEvents& events);
    void send_payload(const ChestContents& /*contents*/);
    void send_payload(const ChatMessage& message);
    void send_payload(const WorldList& payload);
    void send_payload(const GameList& payload);
    void send_payload(const MultiplayerStatus& status);
    void send_payload(const CommunityCenterStatus& status);
};

#endif  // SERVER_SENDER_H
