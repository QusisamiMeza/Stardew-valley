#ifndef SERVER_SENDER_H
#define SERVER_SENDER_H

#include "../../../common/queue.h"
#include "../../../common/thread.h"
#include "../../../common/protocol/messages/world_snapshot.h"
#include "../../../common/protocol/server_protocol.h"

// Thread que toma los snapshots de la queue de salida de un cliente y los
// envia por red. Es la unica via de escritura al socket de ese cliente.
class Sender : public Thread {
public:
    Sender(ServerProtocol& protocol, Queue<WorldSnapshot>& output_queue);

    virtual void run() override;

    Sender(const Sender&) = delete;
    Sender& operator=(const Sender&) = delete;

private:
    ServerProtocol& protocol;
    Queue<WorldSnapshot>& output_queue;
};

#endif // SERVER_SENDER_H
