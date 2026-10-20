#ifndef RECEIVER_H
#define RECEIVER_H

#include "queue.h"
#include "client_protocol.h"
#include "messages/world_snapshot.h"
#include "thread.h"

class ReceiverThread : public Thread {
private:
    Queue<WorldSnapshot>& receive_queue;
    ClientProtocol& protocol;

public:
    ReceiverThread(Queue<WorldSnapshot>& receive_queue, ClientProtocol& protocol);
    
    void run() override;
    
};

#endif // RECEIVER_H
