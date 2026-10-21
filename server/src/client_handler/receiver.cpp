#include "receiver.h"

#include <exception>
#include <iostream>

Receiver::Receiver(uint32_t client_id, ServerProtocol& protocol, Queue<IncomingCommand>& input_queue):
        client_id(client_id),
        protocol(protocol),
        input_queue(input_queue) {
    register_handlers();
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
                // Comando desconocido: cortamos la conexion.
                std::cerr << "Receiver(client " << client_id << "): comando desconocido (" << static_cast<int>(type) << "), cerrando conexion\n";
                break;
            }
            it->second();
        } catch (const ClosedQueue&) {
            break;
        } catch (const std::exception& err) {
            std::cerr << "Receiver(client " << client_id << "): error inesperado: " << err.what() << "\n";
            break;
        }
    }
}

void Receiver::register_handlers() {
    handlers[CommandType::MOVE_INPUT] = [this]() { handle_move_input(); };
    handlers[CommandType::CREATE_GAME] = [this]() { handle_create_game(); };
    handlers[CommandType::JOIN_GAME] = [this]() { handle_join_game(); };
}

void Receiver::handle_move_input() {
    MoveInput move = protocol.receive_move_input();

    // Si el cliente se fue, descartamos el comando
    if (protocol.is_connection_closed()) {
        return;
    }

    input_queue.push(IncomingCommand{
            client_id,
            move,
    });
}

void Receiver::handle_create_game() {
    CreateGame payload = protocol.receive_create_game();

    if (protocol.is_connection_closed()) {
        return;
    }

    input_queue.push(IncomingCommand{
            client_id,
            payload,
    });
}

void Receiver::handle_join_game() {
    JoinGame payload = protocol.receive_join_game();

    if (protocol.is_connection_closed()) {
        return;
    }

    input_queue.push(IncomingCommand{
            client_id,
            payload,
    });
}
