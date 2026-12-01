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

    // Arranca los hilos que envian y reciben
    void start();
    // Cierra la conexion y espera a los hilos, se puede llamar mas de una vez
    void stop();
    // false si se perdio la conexion con el server
    bool is_connected() const;

    // Pide los mundos disponibles y espera la respuesta
    WorldList list_worlds();
    // Pide las partidas guardadas del usuario y espera la respuesta
    GameList list_games(const std::string& username);

    // Crea una partida y espera la respuesta
    JoinResponse create_game(const CreateGame& command);
    // Se une a una partida y espera la respuesta
    JoinResponse join_game(const JoinGame& command);

    // Encola la direccion de movimiento
    void send_command_move(const MoveInput& command);
    // Encola una accion
    void send_action(const Action& action);
    // Encola un cheat
    void send_cheat(const Cheat& cheat);
    // Pide activar el multijugador
    void enable_multiplayer();
    // Avisa que el jugador acepto el fin del dia
    void send_end_day_ok();
    // Saca el proximo snapshot, false si no hay
    bool try_pop_game_state(WorldSnapshot& state);
    // Saca el proximo inventario, false si no hay
    bool try_pop_inventory(Inventory& inventory);
    // Saca la proxima respuesta de multijugador, false si no hay
    bool try_pop_multiplayer_status(MultiplayerStatus& status);
    // Encola un mensaje de chat
    void send_chat(const ChatMessage& message);
    // Saca el proximo mensaje de chat, false si no hay
    bool try_pop_chat(ChatMessage& message);
    // Saca los proximos eventos del juego, false si no hay
    bool try_pop_game_events(GameEvents& events);
    // Saca el proximo estado del centro comunitario, false si no hay
    bool try_pop_community_status(CommunityCenterStatus& status);
    // Saca el proximo contenido de cofre, false si no hay
    bool try_pop_chest_contents(ChestContents& contents);
};

#endif
