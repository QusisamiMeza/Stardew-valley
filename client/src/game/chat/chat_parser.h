#ifndef CHAT_PARSER_H
#define CHAT_PARSER_H

#include <functional>
#include <map>
#include <optional>
#include <string>

#include "messages/chat_message.h"

class ChatParser {
public:
    ChatParser();

    std::optional<ChatMessage> parse(const std::string& raw) const;

private:
    std::map<char, std::function<std::optional<ChatMessage>(const std::string&)>> parsers;
};

#endif  // CHAT_PARSER_H
