#include "animation.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

Animation::Animation(std::vector<int> frames, uint32_t frame_ms, bool loop):
        frames(std::move(frames)), frame_ms(frame_ms), loop(loop) {
    if (this->frames.empty()) {
        throw std::invalid_argument("Animation sin frames");
    }
    if (this->frame_ms == 0) {
        throw std::invalid_argument("Animation con frame_ms en 0");
    }
}

int Animation::frame_at(uint32_t elapsed_ms) const {
    const size_t step = elapsed_ms / frame_ms;
    return frames[loop ? step % frames.size() : std::min(step, frames.size() - 1)];
}

bool Animation::finished(uint32_t elapsed_ms) const {
    return !loop && elapsed_ms / frame_ms >= frames.size();
}
