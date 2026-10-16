#ifndef RECEIVER_H
#define RECEIVER_RECEIVER_HTHREAD_H

#include "../../common/thread.h"
#include "../../common/queue.h"
#include "../../common/protocol/client_protocol.h"
#include "../../common/protocol/messages/world_snapshot.h"

class ReceiverThread : public Thread {
private:
    Queue<WorldSnapshot>& receive_queue;
    ClientProtocol& protocol;
    std::atomic<bool> is_running;

public:
    ReceiverThread(Queue<WorldSnapshot>& receive_queue, ClientProtocol& protocol);
    
    void run() override;
    
};

#endif // RECEIVER_H
