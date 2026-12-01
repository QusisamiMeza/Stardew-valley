#ifndef POSITION_H
#define POSITION_H

#include <cmath>

struct Position {
    float x;
    float y;

    explicit Position(float x = 0.0f, float y = 0.0f): x(x), y(y) {}
};

// El mismo sentido pero de largo 1.
inline Position normalized(Position vector) {
    const float length = std::sqrt((vector.x * vector.x) + (vector.y * vector.y));
    if (!(length > 0.0f)) {
        return Position();
    }

    return Position(vector.x / length, vector.y / length);
}

inline float distance_sq(Position a, Position b) {
    const float dx = a.x - b.x;
    const float dy = a.y - b.y;
    return (dx * dx) + (dy * dy);
}

#endif
