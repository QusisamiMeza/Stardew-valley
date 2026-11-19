#ifndef VICTORY_NOTIFIER_H
#define VICTORY_NOTIFIER_H

#include <cstdint>

class VictoryNotifier {
public:
    virtual void notify_victory() = 0;
    virtual void notify_player(uint32_t client_id) = 0;
    virtual ~VictoryNotifier() = default;

    VictoryNotifier(const VictoryNotifier&) = delete;
    VictoryNotifier& operator=(const VictoryNotifier&) = delete;

protected:
    VictoryNotifier() = default;
};

#endif  // VICTORY_NOTIFIER_H
