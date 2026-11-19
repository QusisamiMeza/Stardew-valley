#include "chat_victory_notifier.h"

ChatVictoryNotifier::ChatVictoryNotifier(ChatManager& chat_manager):
        chat_manager(chat_manager),
        broadcast_text("¡Felicidades! Han completado el centro comunitario y ganado el juego."),
        late_join_text("¡El centro comunitario ya ha sido completado y la partida fue ganada!") {}

void ChatVictoryNotifier::notify_victory() { chat_manager.broadcast_system_info(broadcast_text); }

void ChatVictoryNotifier::notify_player(uint32_t client_id) {
    chat_manager.send_system_info(client_id, late_join_text);
}
