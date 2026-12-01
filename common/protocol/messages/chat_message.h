#ifndef CHAT_MESSAGE_H
#define CHAT_MESSAGE_H

#include <string>

#include "../protocol_enums.h"

struct ChatMessage {
    ChatMessageType type = ChatMessageType::PUBLIC;
    std::string sender_name;
    std::string
            target_name;  // nombre del destinatario (con @ para PRIVATE o comerciante con comando)
    std::string message;
};

#endif  // CHAT_MESSAGE_H
