#ifndef SENDER_H
#define SENDER_H

#include "../../common/thread.h"
#include "../../common/queue.h"
#include "../../common/protocol/client_protocol.h"
#include "../../common/protocol/messages/move_input.h"

class SenderThread : public Thread {
private:
    Queue<MoveInput>& send_queue;
    ClientProtocol& protocol;
    std::atomic<bool> is_running;

public:
    SenderThread(Queue<MoveInput>& send_queue, ClientProtocol& protocol);
    
    void run() override;

};

#endif // SENDER_H