#include "chat_parser.h"

namespace {
std::string trim(const std::string& text) {
    const std::size_t first = text.find_first_not_of(" \t");
    if (first == std::string::npos) {
        return "";
    }
    const std::size_t last = text.find_last_not_of(" \t");
    return text.substr(first, last - first + 1);
}

std::optional<ChatMessage> parse_public(const std::string& text) {
    return ChatMessage{ChatMessageType::PUBLIC, "", "", text};
}

std::optional<ChatMessage> parse_at(const std::string& text) {
    const std::size_t space = text.find(' ');
    if (space == std::string::npos) {
        return std::nullopt;
    }
    const std::string target = text.substr(1, space - 1);
    const std::string body = trim(text.substr(space + 1));
    if (target.empty() || body.empty()) {
        return std::nullopt;
    }

    const ChatMessageType type =
            body.front() == '/' ? ChatMessageType::NPC_COMMAND : ChatMessageType::PRIVATE;
    return ChatMessage{type, "", target, body};
}

std::optional<ChatMessage> parse_npc_command(const std::string& text) {
    return ChatMessage{ChatMessageType::NPC_COMMAND, "", "", text};
}
}  // namespace

ChatParser::ChatParser() {
    parsers['@'] = parse_at;
    parsers['/'] = parse_npc_command;
}

std::optional<ChatMessage> ChatParser::parse(const std::string& raw) const {
    const std::string text = trim(raw);
    if (text.empty()) {
        return std::nullopt;
    }

    const auto it = parsers.find(text.front());
    if (it == parsers.end()) {
        return parse_public(text);
    }
    return it->second(text);
}
