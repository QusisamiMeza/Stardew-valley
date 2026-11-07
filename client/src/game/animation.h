#ifndef ANIMATION_H
#define ANIMATION_H

#include <cstdint>
#include <vector>

// Secuencia de indices de frame (ej: 0,1,0,2) con su velocidad.
// No sabe nada de texturas: cada entidad traduce el indice a un rect.
class Animation {
private:
    std::vector<int> frames;
    uint32_t frame_ms;
    bool loop;

public:
    Animation(std::vector<int> frames, uint32_t frame_ms, bool loop = true);

    int frame_at(uint32_t elapsed_ms) const;
    bool finished(uint32_t elapsed_ms) const;  // solo tiene sentido si !loop
};

#endif
