#ifndef SENDER_H
#define SENDER_H

#include "thread.h"
#include "queue.h"
#include "client_protocol.h"
#include "messages/move_input.h"

class SenderThread : public Thread {
private:
    Queue<MoveInput>& send_queue;
    ClientProtocol& protocol;

public:
    SenderThread(Queue<MoveInput>& send_queue, ClientProtocol& protocol);
    
    void run() override;
};

#endif // SENDER_H