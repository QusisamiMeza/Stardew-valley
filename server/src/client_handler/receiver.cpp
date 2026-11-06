#include "receiver.h"

#include <algorithm>
#include <cctype>
#include <exception>
#include <iostream>
#include <string>
#include <utility>

#include "protocol_enums.h"

namespace {

bool is_valid_token(const std::string& token) {
    if (token.size() != 32)
        return false;
    return std::all_of(token.begin(), token.end(),
                       [](unsigned char ch) { return std::isxdigit(ch); });
}

}  // namespace

Receiver::Receiver(uint32_t client_id, ServerProtocol& protocol, Queue<LobbyCommand>& lobby_queue):
        client_id(client_id),
        protocol(protocol),
        lobby_queue(lobby_queue),
        game_queue(nullptr),
        mode(Mode::LOBBY) {
    register_handlers();
}

void Receiver::enter_game(Queue<GameCommand>& new_game_queue) {
    game_queue.store(&new_game_queue, std::memory_order_release);
    mode.store(Mode::GAME, std::memory_order_release);
}

void Receiver::push_lobby_command(LobbyCommand&& command) {
    if (mode.load(std::memory_order_acquire) != Mode::LOBBY) {
        return;
    }
    lobby_queue.push(command);
}

void Receiver::push_game_command(GameCommand&& command) {
    if (mode.load(std::memory_order_acquire) != Mode::GAME) {
        return;
    }

    Queue<GameCommand>* queue = game_queue.load(std::memory_order_acquire);
    if (queue == nullptr) {
        return;
    }
    queue->push(command);
}

void Receiver::run() {

    while (should_keep_running()) {
        try {
            CommandType type = protocol.receive_command_type();

            // Si el cliente se fue, descartamos el comando
            if (protocol.is_connection_closed()) {
                break;
            }

            auto it = handlers.find(type);
            if (it == handlers.end()) {
                // Comando desconocido
                std::cerr << "Receiver(client " << client_id << "): comando desconocido ("
                          << static_cast<int>(type) << "), cerrando conexion\n";
                break;
            }
            it->second();
        } catch (const ClosedQueue&) {
            break;
        } catch (const std::exception& err) {
            std::cerr << "Receiver(client " << client_id << "): error inesperado: " << err.what()
                      << "\n";
            break;
        }
    }
}

void Receiver::register_handlers() {
    handlers[CommandType::MOVE_INPUT] = [this]() { handle_move_input(); };
    handlers[CommandType::ACTION] = [this]() { handle_action(); };
    handlers[CommandType::CREATE_GAME] = [this]() { handle_create_game(); };
    handlers[CommandType::JOIN_GAME] = [this]() { handle_join_game(); };
    handlers[CommandType::CHAT] = [this]() { handle_chat(); };
    handlers[CommandType::CHEAT] = [this]() { handle_cheat(); };
    handlers[CommandType::LIST_WORLDS] = [this]() { handle_list_worlds(); };
    handlers[CommandType::LIST_GAMES] = [this]() { handle_list_games(); };
    handlers[CommandType::END_DAY_OK] = [this]() { handle_end_day_ok(); };
}

void Receiver::handle_move_input() {
    MoveInput move = protocol.receive_move_input();

    // Si el cliente se fue, descartamos el comando
    if (protocol.is_connection_closed()) {
        return;
    }

    push_game_command(GameCommand{
            client_id,
            move,
    });
}

void Receiver::handle_action() {
    Action action = protocol.receive_action();

    // Si el cliente se fue, descartamos el comando
    if (protocol.is_connection_closed()) {
        return;
    }

    push_game_command(GameCommand{
            client_id,
            action,
    });
}

void Receiver::handle_create_game() {
    CreateGame payload = protocol.receive_create_game();

    if (protocol.is_connection_closed()) {
        return;
    }

    if (!is_valid_token(payload.token)) {
        std::cerr << "Receiver(client " << client_id
                  << "): token invalido en CreateGame, cerrando conexion\n";
        protocol.close();
        stop();
        return;
    }

    push_lobby_command(LobbyCommand{
            client_id,
            payload,
    });
}

void Receiver::handle_join_game() {
    JoinGame payload = protocol.receive_join_game();

    if (protocol.is_connection_closed()) {
        return;
    }

    if (!is_valid_token(payload.token)) {
        std::cerr << "Receiver(client " << client_id
                  << "): token invalido en JoinGame, cerrando conexion\n";
        protocol.close();
        stop();
        return;
    }

    push_lobby_command(LobbyCommand{
            client_id,
            payload,
    });
}

void Receiver::handle_chat() {
    ChatMessage payload = protocol.receive_chat_message();

    if (protocol.is_connection_closed()) {
        return;
    }

    push_game_command(GameCommand{
            client_id,
            payload,
    });
}

void Receiver::handle_cheat() {
    Cheat cheat = protocol.receive_cheat();

    if (protocol.is_connection_closed()) {
        return;
    }

    push_game_command(GameCommand{
            client_id,
            cheat,
    });
}

void Receiver::handle_list_worlds() {
    if (protocol.is_connection_closed())
        return;
    push_lobby_command(LobbyCommand{client_id, ListWorlds{}});
}

void Receiver::handle_list_games() {
    auto payload = protocol.receive_list_games();
    if (protocol.is_connection_closed())
        return;
    if (!is_valid_token(payload.token)) {
        std::cerr << "Receiver(client " << client_id
                  << "): token invalido en ListGames, cerrando conexion\n";
        protocol.close();
        stop();
        return;
    }
    push_lobby_command(LobbyCommand{client_id, std::move(payload)});
}

void Receiver::handle_end_day_ok() {
    if (protocol.is_connection_closed())
        return;
    push_game_command(GameCommand{client_id, EndDayOk{}});
}
