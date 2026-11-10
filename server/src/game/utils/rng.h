#ifndef RNG_H
#define RNG_H

#include <cstdint>
#include <random>

// Random Number Generator
// Util para calidad de productos y luego para cant de monedas
// iniciales, enimigos que droppean plata y etc.
class Rng {
public:
    explicit Rng(uint32_t seed = 0): engine(seed == 0 ? std::random_device{}() : seed) {}

    uint8_t roll(uint8_t sides) {
        if (sides == 0) {
            return 0;
        }
        std::uniform_int_distribution<unsigned> faces(0, static_cast<unsigned>(sides) - 1);
        return static_cast<uint8_t>(faces(engine));
    }

private:
    std::mt19937 engine;
};

#endif  // RNG_H
