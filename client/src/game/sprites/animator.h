#ifndef ANIMATOR_H
#define ANIMATOR_H

#include <cstdint>
#include <string>
#include <unordered_map>

#include "animation.h"

// Clips de un tipo de entidad (ej: "walk", "idle"). Vive en el catalogo.
using AnimationSet = std::unordered_map<std::string, Animation>;

// Estado de UNA entidad: que clip corre y desde cuando.
class Animator {
private:
    const AnimationSet& set;  // compartido, debe sobrevivir al Animator
    const Animation* current = nullptr;
    uint32_t started_at = 0;

public:
    explicit Animator(const AnimationSet& set): set(set) {}

    void play(const std::string& name, uint32_t now);
    void restart(const std::string& name, uint32_t now);
    int frame(uint32_t now) const;
    bool finished(uint32_t now) const;
};

#endif
