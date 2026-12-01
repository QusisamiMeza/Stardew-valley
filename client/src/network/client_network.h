#ifndef CLIENT_NETWORK_H
#define CLIENT_NETWORK_H

#include <string>

#include "client_protocol.h"
#include "messages.h"
#include "outgoing_command.h"
#include "receiver.h"
#include "sender.h"

class ClientNetwork {
private:
    ClientProtocol protocol;

    Queue<OutgoingCommand> send_queue;
    Queue<WorldSnapshot> receive_queue;
    Queue<Inventory> inventory_queue;
    Queue<MultiplayerStatus> multiplayer_queue;
    Queue<ChatMessage> chat_queue;
    Queue<GameEvents> events_queue;
    Queue<CommunityCenterStatus> community_queue;
    Queue<ChestContents> chest_queue;

    SenderThread sender;
    ReceiverThread receiver;
    bool started = false;

public:
    ClientNetwork(const char* hostname, const char* servername);
    ~ClientNetwork();

    void start();
    void stop();
    bool is_connected() const;

    WorldList list_worlds();
    GameList list_games(const std::string& username);

    JoinResponse create_game(const CreateGame& command);
    JoinResponse join_game(const JoinGame& command);

    void send_command_move(const MoveInput& command);
    void send_action(const Action& action);
    void send_cheat(const Cheat& cheat);
    void enable_multiplayer();
    void send_end_day_ok();
    bool try_pop_game_state(WorldSnapshot& state);
    bool try_pop_inventory(Inventory& inventory);
    bool try_pop_multiplayer_status(MultiplayerStatus& status);
    void send_chat(const ChatMessage& message);
    bool try_pop_chat(ChatMessage& message);
    bool try_pop_game_events(GameEvents& events);
    bool try_pop_community_status(CommunityCenterStatus& status);
    bool try_pop_chest_contents(ChestContents& contents);
};

#endif
