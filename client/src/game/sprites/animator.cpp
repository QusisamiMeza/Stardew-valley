#include "animator.h"

#include <stdexcept>

void Animator::play(const std::string& name, uint32_t now) {
    const auto it = set.find(name);
    if (it == set.end()) {
        throw std::runtime_error("Animacion desconocida: " + name);
    }
    if (current == &it->second) {
        return;
    }
    current = &it->second;
    started_at = now;
}

int Animator::frame(uint32_t now) const {
    return current ? current->frame_at(now - started_at) : 0;
}

bool Animator::finished(uint32_t now) const {
    return current && current->finished(now - started_at);
}

void Animator::restart(const std::string& name, uint32_t now) {
    current = nullptr;
    play(name, now);
}
