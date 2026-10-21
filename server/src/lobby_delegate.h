#ifndef LOBBY_DELEGATE_H
#define LOBBY_DELEGATE_H

// Interfaz que usa LobbyThread para pedirle al MatchesMonitor que haga el
// trabajo de cada tick.
class LobbyDelegate {
public:
    // Un tick del lobby. Lanza ClosedQueue si el server se esta apagando.
    virtual void lobby_tick() = 0;

    virtual ~LobbyDelegate() = default;

    LobbyDelegate(const LobbyDelegate&) = delete;
    LobbyDelegate& operator=(const LobbyDelegate&) = delete;

protected:
    LobbyDelegate() = default;
};

#endif  // LOBBY_DELEGATE_H
