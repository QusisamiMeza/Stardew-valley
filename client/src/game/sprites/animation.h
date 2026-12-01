#ifndef ANIMATION_H
#define ANIMATION_H

#include <cstdint>
#include <vector>

class Animation {
private:
    std::vector<int> frames;
    uint32_t frame_ms;
    bool loop;

public:
    Animation(std::vector<int> frames, uint32_t frame_ms, bool loop = true);

    // Indice de frame tras elapsed_ms, sin loop se queda en el ultimo
    int frame_at(uint32_t elapsed_ms) const;
};

#endif
