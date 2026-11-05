#ifndef MATCH_H
#define MATCH_H

#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <vector>

#include "../../../common/protocol/messages/world_snapshot.h"
#include "../../../common/protocol/protocol_enums.h"
#include "../../../common/queue.h"
#include "../../../common/socket.h"
#include "../client_handler/client_handler.h"
#include "../client_handler/incoming_command.h"
#include "../client_handler/server_message.h"

#include "game_loop.h"
#include "game_loop_delegate.h"

// Representa una partida activa con su ciclo de juego, clientes y queue de comandos.
class Match: public GameLoopDelegate {
public:
    // Inicializa la partida con el mapa base, código de acceso e ID del mapa.
    Match(Map initial_map, std::string code, std::string map_id,
          std::shared_ptr<SaveRepository> saves = nullptr, GameSave initial_save = {},
          std::string owner_token_hash = "");

    GameInfo get_game_info() const;
    bool is_multiplayer() const;
    std::string owner_name() const;
    std::string owner_token_hash() const;
    bool has_player_token(const std::string& token_hash) const;

    // Inicia el hilo del ciclo de juego.
    void start();

    // Detiene la partida y cierra la queue de comandos.
    void stop();

    // Espera la finalización del hilo de la partida.
    void join();

    JoinStatus can_join(const std::string& player_name, const std::string& token_hash) const;

    // Agrega un cliente a la partida.
    JoinStatus try_join_client(std::unique_ptr<ClientHandler>& handler,
                               const std::string& player_name);

    // Enqueue un comando entrante. Lanza ClosedQueue si la partida se está cerrando.
    void enqueue(const IncomingCommand& command);

    // Retorna la queue de comandos de entrada.
    Queue<IncomingCommand>& get_input_queue();

    // Retorna el ID de red del mapa.
    const std::string& get_map_name() const;

    // Determina si la partida alcanzó el límite de jugadores.
    bool is_full() const;

    // Determina si un nombre de jugador ya está en uso en la partida.
    bool has_player_name(const std::string& name) const;

    // Envía el estado del mundo a todos los jugadores activos.
    void broadcast(const WorldSnapshot& snapshot) override;

    // Retorna la cantidad de clientes conectados.
    std::size_t client_count() const;

    Match(const Match&) = delete;
    Match& operator=(const Match&) = delete;

private:
    std::string game_code;
    std::string map_id;
    GameInfo game_info;
    Queue<IncomingCommand> input_queue;
    GameLoop game_loop;

    mutable std::mutex clients_mtx;
    std::map<uint32_t, std::unique_ptr<ClientHandler>> clients;
    std::string owner_name_val;
    std::string owner_hash;
    bool multiplayer_mode;
    std::set<std::string> known_token_hashes;
    std::map<std::string, std::string> known_player_tokens;
    std::set<uint32_t> playing_clients;
    std::set<std::string> joined_names;
    std::map<uint32_t, std::string> name_by_client;

    // Ejecuta la lógica de actualización por cada tick del juego.
    void on_tick() override;

    // Responde el resultado de un intento de unión al cliente.
    void respond_join(uint32_t client_id, JoinStatus status, const std::string& player_name,
                      const std::string& token_hash = "") override;

    // Envía el inventario a un cliente puntual.
    void send_inventory(uint32_t client_id, const Inventory& inventory) override;

    // Notifica la desconexión de un cliente.
    void notify_player_left(uint32_t client_id);

    void deliver_chat(uint32_t client_id, const ChatMessage& message) override;

    void broadcast_chat(const ChatMessage& message) override;

    // Remueve y retorna los clientes desconectados (requiere clients_mtx tomado).
    std::vector<std::unique_ptr<ClientHandler>> reap_dead_clients_locked();
};

#endif  // MATCH_H
