#ifndef MATCH_H
#define MATCH_H

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>

#include "../../../common/protocol/messages/world_snapshot.h"
#include "../../../common/protocol/protocol_enums.h"
#include "../../../common/queue.h"
#include "../../../common/socket.h"
#include "../client_handler/client_handler.h"
#include "../client_handler/game_command.h"
#include "../client_handler/server_message.h"
#include "../game_config.h"
#include "../users_monitor.h"

#include "clients_monitor.h"
#include "game_loop.h"
#include "game_loop_delegate.h"

// Representa una partida activa con su ciclo de juego, clientes y queue de comandos.
class Match: public GameLoopDelegate {
public:
    // Inicializa la partida con el mapa base, nombre, código de invitación e ID del mapa.
    Match(Map initial_map, std::string game_name, std::string invite_code, std::string map_id,
          std::shared_ptr<SaveRepository> saves = nullptr, GameSave initial_save = {},
          std::string owner_username = "", GameConfig game_config = {},
          UsersMonitor* users = nullptr);

    GameInfo get_game_info();
    const std::string& get_invite_code() const;
    const std::string& get_game_name() const;
    bool is_multiplayer();
    std::string owner_name();
    std::string owner_username();
    bool has_user(const std::string& username);
    std::string player_name_for_user(const std::string& username);
    PlayerAppearance player_appearance_for_user(const std::string& username);
    bool is_user_connected(const std::string& username);

    // Inicia el hilo del ciclo de juego.
    void start();

    // Detiene la partida y cierra la queue de comandos.
    void stop();

    // Espera la finalización del hilo de la partida.
    void join();

    // Agrega un cliente a la partida.
    JoinStatus reserve_client(std::unique_ptr<ClientHandler>& handler, const std::string& username,
                              const std::string& player_name,
                              const PlayerAppearance& appearance = {});

    // Enqueue un comando entrante. Lanza ClosedQueue si la partida se está cerrando.
    void enqueue(const GameCommand& command);

    // Retorna la queue de comandos de entrada.
    Queue<GameCommand>& get_input_queue();

    // Retorna el ID de red del mapa.
    const std::string& get_map_name() const;

    // Determina si la partida alcanzó el límite de jugadores.
    bool is_full();

    // Determina si un nombre de jugador ya está en uso en la partida.
    bool has_player_name(const std::string& name);

    // Envía el estado del mundo a todos los jugadores activos.
    void broadcast(const WorldSnapshot& snapshot) override;

    // Envía los eventos del tick a todos los jugadores activos.
    void broadcast_events(const GameEvents& events) override;

    void broadcast_community_center_status(const CommunityCenterStatus& status) override;

    void send_community_center_status(uint32_t client_id,
                                      const CommunityCenterStatus& status) override;

    // Retorna la cantidad de clientes conectados.
    std::size_t client_count();

    Match(const Match&) = delete;
    Match& operator=(const Match&) = delete;

private:
    std::string game_name;
    std::string invite_code;
    std::string map_id;
    GameInfo game_info;
    GameConfig config;
    UsersMonitor* users;
    Queue<GameCommand> input_queue;
    ClientsMonitor clients;
    GameLoop game_loop;

    std::size_t connected_client_count() override;

    // Ejecuta la lógica de actualización por cada tick del juego.
    void on_tick() override;

    // Responde el resultado de un intento de unión al cliente.
    void respond_join(uint32_t client_id, JoinStatus status, const std::string& player_name,
                      const std::string& username = "") override;

    // Envía el inventario a un cliente puntual.
    void send_inventory(uint32_t client_id, const Inventory& inventory) override;

    // Envía el contenido de un cofre a un cliente puntual
    void send_chest_contents(uint32_t client_id, const ChestContents& contents) override;

    // Notifica la desconexión de un cliente.
    void notify_player_left(uint32_t client_id);

    void deliver_chat(uint32_t client_id, const ChatMessage& message) override;

    void broadcast_chat(const ChatMessage& message) override;

    bool enable_multiplayer(uint32_t client_id) override;
};

#endif  // MATCH_H
