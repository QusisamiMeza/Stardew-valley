#include "acceptor.h"

#include <exception>
#include <iostream>
#include <utility>

#include "lobby_manager.h"

Acceptor::Acceptor(const char* servname, LobbyManager& lobby):
        listening_socket(servname), lobby(lobby), next_client_id(1) {}

void Acceptor::run() {
    while (should_keep_running()) {
        try {
            Socket peer = listening_socket.accept();
            lobby.accept_client(std::move(peer), next_client_id++);
        } catch (const std::exception& err) {
            // accept() falla cuando el socket listener se cierra en stop()
            if (!should_keep_running()) {
                break;
            }
            std::cerr << "Acceptor: error inesperado: " << err.what() << "\n";
        }
    }
}

void Acceptor::stop() {
    Thread::stop();
    // Desbloquea el accept() que esta esperando conexiones.
    try {
        listening_socket.shutdown(2);
    } catch (const std::exception&) {
        // Ya estaba cerrado.
    }
    try {
        listening_socket.close();
    } catch (const std::exception&) {
        // Ya estaba cerrado.
    }
}
