#include "lobby_thread.h"

#include <chrono>
#include <thread>

#include "../../common/queue.h"

constexpr auto LOBBY_TICK = std::chrono::milliseconds(16);  // ~60 Hz

LobbyThread::LobbyThread(LobbyDelegate& delegate): delegate(delegate) {}

void LobbyThread::run() {
    auto next_tick = std::chrono::steady_clock::now();

    while (should_keep_running()) {
        try {
            delegate.lobby_tick();
        } catch (const ClosedQueue&) {
            // stop_all() cerro la lobby_queue: el server se esta apagando.
            break;
        }

        next_tick += LOBBY_TICK;
        if (next_tick < std::chrono::steady_clock::now()) {
            next_tick = std::chrono::steady_clock::now();
        }
        std::this_thread::sleep_until(next_tick);
    }
}
