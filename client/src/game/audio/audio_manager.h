#ifndef AUDIO_MANAGER_H
#define AUDIO_MANAGER_H

#include <cstdint>
#include <optional>

#include <SDL2pp/SDL2pp.hh>

#include "map/map.h"
#include "messages/world_snapshot.h"

#include "music_player.h"

class AudioManager {
public:
    AudioManager(SDL2pp::Mixer& mixer, const Map& map, uint32_t local_player_id);

    void update(const WorldSnapshot& snapshot);

    AudioManager(const AudioManager&) = delete;
    AudioManager& operator=(const AudioManager&) = delete;

private:
    MusicPlayer music;
    const Map& map;
    uint32_t local_player_id;
    std::optional<uint16_t> last_zone;

    static const char* track_for(ZoneType type);
};

#endif
