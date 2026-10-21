#ifndef LOBBY_THREAD_H
#define LOBBY_THREAD_H

#include "../../common/thread.h"
#include "lobby_delegate.h"


class LobbyThread : public Thread {
public:
    explicit LobbyThread(LobbyDelegate& delegate);

    virtual void run() override;

    LobbyThread(const LobbyThread&) = delete;
    LobbyThread& operator=(const LobbyThread&) = delete;

private:
    LobbyDelegate& delegate;
};

#endif  // LOBBY_THREAD_H
