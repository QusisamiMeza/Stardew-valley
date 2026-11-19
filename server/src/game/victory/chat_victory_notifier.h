#ifndef CHAT_VICTORY_NOTIFIER_H
#define CHAT_VICTORY_NOTIFIER_H

#include <cstdint>
#include <string>

#include "../social/chat_manager.h"

#include "victory_notifier.h"

class ChatVictoryNotifier: public VictoryNotifier {
public:
    explicit ChatVictoryNotifier(ChatManager& chat_manager);
    ~ChatVictoryNotifier() override = default;

    void notify_victory() override;
    void notify_player(uint32_t client_id) override;

    ChatVictoryNotifier(const ChatVictoryNotifier&) = delete;
    ChatVictoryNotifier& operator=(const ChatVictoryNotifier&) = delete;

private:
    ChatManager& chat_manager;
    const std::string broadcast_text;
    const std::string late_join_text;
};

#endif  // CHAT_VICTORY_NOTIFIER_H
