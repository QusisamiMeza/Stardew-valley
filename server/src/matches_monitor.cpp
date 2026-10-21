#include "matches_monitor.h"

#include <exception>
#include <stdexcept>
#include <utility>
#include <variant>
#include <vector>

#include "game/game_limits.h"

MatchesMonitor::MatchesMonitor(const MapRegistry& maps): maps(maps), lobby_queue(), mtx(), lobby_clients(), matches(), match_code_by_client(), lobby(*this) {
    if (maps.find(DEFAULT_MAP_NAME) == nullptr) {
        throw std::runtime_error( std::string("MatchesMonitor: el registro no tiene el mapa por defecto: ") + DEFAULT_MAP_NAME);
    }
}

void MatchesMonitor::start() { lobby.start(); }

void MatchesMonitor::accept_client(Socket socket, uint32_t client_id) {
    auto handler = std::make_unique<ClientHandler>(std::move(socket), client_id, lobby_queue);

    std::lock_guard<std::mutex> lock(mtx);
    ClientHandler& stored = *lobby_clients.emplace(client_id, std::move(handler)).first->second;
    // El alta en lobby_clients va antes de start(): si el cliente manda su
    // CREATE/JOIN apenas conecta, el lobby ya lo encuentra.
    stored.start();
}

void MatchesMonitor::stop_all() {
    std::lock_guard<std::mutex> lock(mtx);

    // Primero el lobby: deja de ruteear antes de apagar los matches.
    lobby.stop();
    for (auto& entry : matches) {
        entry.second->stop();
    }
    for (auto& entry : lobby_clients) {
        entry.second->stop();
    }
    try {
        lobby_queue.close();
    } catch (const std::exception&) {
        // Ya estaba cerrada.
    }
}

void MatchesMonitor::join_all() {
    // Copiar los punteros y unir SIN el mutex
    std::vector<Match*> running_matches;
    std::vector<ClientHandler*> running_lobby_clients;
    {
        std::lock_guard<std::mutex> lock(mtx);
        for (auto& entry : matches) {
            running_matches.push_back(entry.second.get());
        }
        for (auto& entry : lobby_clients) {
            running_lobby_clients.push_back(entry.second.get());
        }
    }

    lobby.join();
    for (Match* match : running_matches) {
        match->join();
    }
    for (ClientHandler* handler : running_lobby_clients) {
        handler->join();
    }
}

void MatchesMonitor::lobby_tick() {
    // Rutea los comandos pendientes
    IncomingCommand command;
    while (lobby_queue.try_pop(command)) {
        std::lock_guard<std::mutex> lock(mtx);
        route_locked(command);
    }

    {
        std::lock_guard<std::mutex> lock(mtx);
        reap_lobby_clients_locked();
    }
}

void MatchesMonitor::route_locked(const IncomingCommand& command) {
    std::visit([this, &command](const auto& payload) {
        handle_payload(command.client_id, payload);
    }, command.payload);
}

void MatchesMonitor::handle_payload(uint32_t client_id, const CreateGame& payload) {
    if (lobby_clients.count(client_id) == 0) {
        route_to_joined_match_locked(client_id, IncomingCommand{client_id, payload});
        return;
    }

    if (payload.player_name.empty() || payload.player_name.size() > MAX_PLAYER_NAME_LENGTH) {
        // INVALID_NAME no distingue que campo fallo: limitacion del protocolo actual, no se resuelve aca.
        send_join_response_locked(client_id, JoinStatus::INVALID_NAME, payload.game_name);
        return;
    }

    if (payload.game_name.empty() || payload.game_name.size() > MAX_MATCH_CODE_LENGTH || matches.count(payload.game_name) != 0) {
        // Nombre vacio, demasiado largo o ya tomado: no se crea nada y el cliente sigue en el lobby, puede reintentar.
        send_join_response_locked(client_id, JoinStatus::INVALID_NAME, payload.game_name);
        return;
    }

    // Mapa vacio = el por defecto; inexistente = no se crea la partida.
    const std::string wanted_map = payload.map_name.empty() ? std::string(DEFAULT_MAP_NAME) : payload.map_name;
    const Map* initial_map = maps.find(wanted_map);
    if (initial_map == nullptr) {
        send_join_response_locked(client_id, JoinStatus::GAME_NOT_FOUND, payload.game_name);
        return;
    }

    create_match_locked(client_id, payload, *initial_map);
}

void MatchesMonitor::create_match_locked(uint32_t client_id, const CreateGame& payload, const Map& initial_map) {
    auto new_match = std::make_unique<Match>(initial_map, payload.game_name, [this](uint32_t left_id) { remove_client_routing(left_id); });
    Match* match = new_match.get();
    matches.emplace(payload.game_name, std::move(new_match));
    transfer_to_match_locked(client_id, *match, payload.game_name, IncomingCommand{client_id, payload});
    // El match arranca recien con su primer cliente adentro.
    match->start();
}

void MatchesMonitor::handle_payload(uint32_t client_id, const JoinGame& payload) {
    if (lobby_clients.count(client_id) == 0) {
        route_to_joined_match_locked(client_id, IncomingCommand{client_id, payload});
        return;
    }

    auto it = matches.find(payload.game_code);
    if (it == matches.end()) {
        // Codigo inexistente: responde ahi mismo y queda en el lobby
        send_join_response_locked(client_id, JoinStatus::GAME_NOT_FOUND, payload.game_code);
        return;
    }

    transfer_to_match_locked(client_id, *it->second, payload.game_code, IncomingCommand{client_id, payload});
}

// PlayerLeft lo genera cada Match internamente y nunca llega por la
// lobby_queue. Se declara solo porque std::visit exige cubrir todos los tipos.
void MatchesMonitor::handle_payload(uint32_t client_id, const MoveInput& payload) {
    route_to_joined_match_locked(client_id, IncomingCommand{client_id, payload});
}

void MatchesMonitor::handle_payload(uint32_t, const PlayerLeft&) {}

void MatchesMonitor::transfer_to_match_locked(uint32_t client_id, Match& match, const std::string& game_code, const IncomingCommand& command) {
    // Trasladar el handler lobby_clients -> match ANTES de reenviar el comando
    match.add_client(std::move(lobby_clients.at(client_id)));
    lobby_clients.erase(client_id);
    // El match valida recien en su game loop, asi que un echazo suyo (GAME_FULL, nombre duplicado) 
    // deja al cliente mapeado a  esta partida y fuera del lobby, sin estar en el mundo.
    match_code_by_client[client_id] = game_code;
    match.enqueue(command);
}

void MatchesMonitor::route_to_joined_match_locked(uint32_t client_id,
                                                  const IncomingCommand& command) {
    auto it = match_code_by_client.find(client_id);
    if (it == match_code_by_client.end()) {
        // Todavia no esta en ninguna partida: MOVE_INPUT prematuro.
        return;
    }

    auto match_it = matches.find(it->second);
    if (match_it == matches.end()) {
        return;
    }

    try {
        match_it->second->enqueue(command);
    } catch (const ClosedQueue&) {
        // El match se esta apagando: el comando ya no importa.
    }
}

void MatchesMonitor::send_join_response_locked(uint32_t client_id, JoinStatus status, const std::string& code) {
    auto it = lobby_clients.find(client_id);
    if (it == lobby_clients.end()) {
        return;
    }
    it->second->push_event(ServerMessage(JoinResponse{status, client_id, code}));
}

void MatchesMonitor::remove_client_routing(uint32_t client_id) {
    std::lock_guard<std::mutex> lock(mtx);
    match_code_by_client.erase(client_id);
}

void MatchesMonitor::reap_lobby_clients_locked() {
    for (auto it = lobby_clients.begin(); it != lobby_clients.end();) {
        ClientHandler& client = *it->second;

        if (!client.is_disconnected()) {
            ++it;
            continue;
        }

        client.stop();
        client.join();
        it = lobby_clients.erase(it);
    }
}
