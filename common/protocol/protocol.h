#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <arpa/inet.h>

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "../socket.h"

// Clase base de los protocolos de cliente y servidor.
// Tiene el socket y los helpers de (de)serializacion de strings y vectores,
// evitando duplicarlos en ambos protocolos.
class Protocol {
public:
    
    explicit Protocol(Socket socket);

    void close();

    Protocol(const Protocol&) = delete;
    Protocol& operator=(const Protocol&) = delete;

protected:
    Socket socket;

    void send_string(const std::string& str);
    std::string receive_string();

    // Template para serializar cualquier vector
    template<typename T, typename Serializer>
    void send_vector(const std::vector<T>& vec, Serializer serializer) {
        uint16_t cnt_net = htons(static_cast<uint16_t>(vec.size()));
        socket.sendall(&cnt_net, sizeof(cnt_net));
        for (const auto& item : vec) {
            serializer(item);
        }
    }

    // Template para deserializar cualquier vector
    template<typename T, typename Deserializer>
    std::vector<T> receive_vector(Deserializer deserializer) {
        uint16_t cnt_net;
        socket.recvall(&cnt_net, sizeof(cnt_net));
        uint16_t cnt = ntohs(cnt_net);

        std::vector<T> vec;
        vec.reserve(cnt);
        for (uint16_t i = 0; i < cnt; ++i) {
            vec.push_back(deserializer());
        }
        return vec;
    }

};

#endif // PROTOCOL_H
