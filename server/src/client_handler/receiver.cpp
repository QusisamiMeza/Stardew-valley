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

            // El peer cerro la conexion: recvall devolvio 0 y el socket
            // quedo marcado como cerrado. Terminamos el thread.
            if (protocol.is_connection_closed()) {
                break;
            }

            auto it = handlers.find(type);
            if (it == handlers.end()) {
                // Comando desconocido: no podemos re-sincronizar el stream,
                // cortamos la conexion.
                std::cerr << "Receiver(client " << client_id << "): comando desconocido ("
                          << static_cast<int>(type) << "), cerrando conexion\n";
                break;
            }
            it->second();
        } catch (const ClosedQueue&) {
            break;
        } catch (const std::exception& err) {
            // Error inesperado (no un cierre controlado): lo exponemos en vez
            // de cortar el loop en silencio.
            std::cerr << "Receiver(client " << client_id << "): error inesperado: " << err.what()
                      << "\n";
            break;
        }
    }
}

void Receiver::register_handlers() {
    handlers[CommandType::MOVE_INPUT] = [this]() { handle_move_input(); };
}

void Receiver::handle_move_input() {
    MoveInput move = protocol.receive_move_input();

    // El peer puede cerrar entre el opcode y el payload: recvall devuelve 0
    // sin lanzar y `move` queda con basura. Descartamos el comando.
    if (protocol.is_connection_closed()) {
        return;
    }

    input_queue.push(IncomingCommand{
            client_id,
            CommandType::MOVE_INPUT,
            move,
    });
}
