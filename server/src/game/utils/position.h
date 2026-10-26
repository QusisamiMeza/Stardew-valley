#ifndef POSITION_H
#define POSITION_H

struct Position {
    float x;
    float y;

    explicit Position(float x = 0.0f, float y = 0.0f): x(x), y(y) {}
};

#endif
