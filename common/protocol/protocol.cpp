#include "protocol.h"

Protocol::Protocol(Socket socket) : socket(std::move(socket)) {}

void Protocol::send_string(const std::string& str) {
    uint16_t len = htons(static_cast<uint16_t>(str.size()));
    socket.sendall(&len, sizeof(len));
    if (!str.empty()) {
        socket.sendall(str.data(), str.size());
    }
}

std::string Protocol::receive_string() {
    uint16_t len_net;
    socket.recvall(&len_net, sizeof(len_net));
    uint16_t len = ntohs(len_net);

    std::string str(len, '\0');
    if (len > 0) {
        socket.recvall(str.data(), len);
    }

    return str;
}

void Protocol::close() {
    if (socket.is_stream_send_closed() && socket.is_stream_recv_closed()) {
        return;
    }

    try {
        socket.shutdown(2);
    } catch (...) {
        // La conexion ya estaba cerrada (por ejemplo, el peer se fue).
        // No es un error: el objetivo era dejarla cerrada.
    }
}
