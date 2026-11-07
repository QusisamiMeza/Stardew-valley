#include "receiver.h"

ReceiverThread::ReceiverThread(Queue<WorldSnapshot>& receive_queue,
                               Queue<Inventory>& inventory_queue, ClientProtocol& protocol):
        receive_queue(receive_queue), inventory_queue(inventory_queue), protocol(protocol) {}

void ReceiverThread::run() {
    while (should_keep_running()) {
        try {
            ServerEventType type = protocol.receive_event_type();
            // antes de todo agregar si la coneccion esta cerrada -> break
            if (type == ServerEventType::WORLD_SNAPSHOT) {
                WorldSnapshot snapshot = protocol.receive_world_snapshot();
                receive_queue.push(snapshot);
            } else if (type == ServerEventType::JOIN_RESPONSE) {
                protocol.receive_join_response();
            } else if (type == ServerEventType::INVENTORY_UPDATE) {
                inventory_queue.push(protocol.receive_inventory());
            } else {
                break;
            }
        } catch (const std::exception& e) {
            break;
        }
    }
}
