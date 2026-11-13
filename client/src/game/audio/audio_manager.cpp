#include "audio_manager.h"

AudioManager::AudioManager(SDL2pp::Mixer& mixer, const Map& map, uint32_t local_player_id):
        music(mixer), map(map), local_player_id(local_player_id) {}

void AudioManager::update(const WorldSnapshot& snapshot) {
    for (const PlayerSnapshot& player: snapshot.players) {
        if (player.player_id != local_player_id) {
            continue;
        }

        if (last_zone == player.zone_id) {
            return;
        }

        last_zone = player.zone_id;

        if (const Zone* zone = map.find_zone(player.zone_id)) {
            music.play(track_for(zone->type()));
        }
        
        return;
    }
}

const char* AudioManager::track_for(ZoneType type) {
    switch (type) {
        case ZoneType::DUNGEON:
            return "music/dungeon.ogg";
        case ZoneType::TOWN:
            return "music/town.ogg";
        case ZoneType::FARM:
        case ZoneType::BARN:
        case ZoneType::HOUSE:
        default:
            return "music/farm.ogg";
    }
}
