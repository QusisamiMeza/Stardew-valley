#ifndef RECEIVER_H
#define RECEIVER_H

#include <functional>
#include <map>

#include "messages/chat_message.h"
#include "messages/chest_contents.h"
#include "messages/community_center_status.h"
#include "messages/game_events.h"
#include "messages/inventory.h"
#include "messages/multiplayer_status.h"
#include "messages/world_snapshot.h"

#include "client_protocol.h"
#include "queue.h"
#include "thread.h"

class ReceiverThread: public Thread {
private:
    Queue<WorldSnapshot>& receive_queue;
    Queue<Inventory>& inventory_queue;
    Queue<MultiplayerStatus>& multiplayer_queue;
    Queue<ChatMessage>& chat_queue;
    Queue<GameEvents>& events_queue;
    Queue<CommunityCenterStatus>& community_queue;
    Queue<ChestContents>& chest_queue;
    ClientProtocol& protocol;

    std::map<ServerEventType, std::function<void()>> handlers;
    void register_handlers();

public:
    ReceiverThread(Queue<WorldSnapshot>& receive_queue, Queue<Inventory>& inventory_queue,
                   Queue<MultiplayerStatus>& multiplayer_queue, Queue<ChatMessage>& chat_queue,
                   Queue<GameEvents>& events_queue, Queue<CommunityCenterStatus>& community_queue,
                   Queue<ChestContents>& chest_queue, ClientProtocol& protocol);

    // Recibe mensajes del server y los deja en su cola
    void run() override;
};

#endif  // RECEIVER_H
