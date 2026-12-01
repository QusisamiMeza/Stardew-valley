#ifndef ANIMATOR_H
#define ANIMATOR_H

#include <cstdint>
#include <string>
#include <unordered_map>

#include "animation.h"

using AnimationSet = std::unordered_map<std::string, Animation>;

class Animator {
private:
    const AnimationSet& set;  // compartido, debe sobrevivir al Animator
    const Animation* current = nullptr;
    uint32_t started_at = 0;

public:
    explicit Animator(const AnimationSet& set): set(set) {}

    // Cambia al clip name; si ya estaba corriendo, no lo reinicia
    void play(const std::string& name, uint32_t now);

    // Arranca name desde su primer frame aunque ya estuviera corriendo
    void restart(const std::string& name, uint32_t now);

    // Indice de frame del clip actual en el instante now
    int frame(uint32_t now) const;
};

#endif
