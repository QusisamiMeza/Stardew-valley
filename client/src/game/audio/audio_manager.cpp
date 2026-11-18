#include "audio_manager.h"

#include <algorithm>
#include <iostream>

const int MUSIC_LEVELS = 16;
const int DEFAULT_MUSIC_LEVEL = 1;
const int DEFAULT_EFFECTS_VOLUME = MIX_MAX_VOLUME / 8;

const int STEPS_CHANNEL = 0;

AudioManager::AudioManager(SDL2pp::Mixer& mixer, const Map& map, uint32_t local_player_id):
        mixer(mixer), catalog(sounds), music(mixer), map(map), local_player_id(local_player_id) {
    level = DEFAULT_MUSIC_LEVEL;
    music.set_volume(level * MIX_MAX_VOLUME / MUSIC_LEVELS);
    mixer.SetVolume(-1, DEFAULT_EFFECTS_VOLUME);
    mixer.ReserveChannels(1);
}

void AudioManager::update(const WorldSnapshot& snapshot) {
    if (last_tick == snapshot.current_tick) {
        return;
    }
    last_tick = snapshot.current_tick;

    const std::optional<PlayerSnapshot> now = find_snapshot(snapshot);
    if (!now) {
        return;
    }

    if (!last_snapshot || last_snapshot->zone_id != now->zone_id) {
        update_music(*now);
    }

    if (last_snapshot) {
        update_effects(*last_snapshot, *now);
    }

    last_snapshot = *now;
}

std::optional<PlayerSnapshot> AudioManager::find_snapshot(const WorldSnapshot& snapshot) const {
    const auto it = std::find_if(
            snapshot.players.begin(), snapshot.players.end(),
            [this](const PlayerSnapshot& player) { return player.player_id == local_player_id; });

    if (it == snapshot.players.end()) {
        return std::nullopt;
    }
    return *it;
}

void AudioManager::update_music(const PlayerSnapshot& now) {
    if (const Zone* zone = map.find_zone(now.zone_id)) {
        music.play(catalog.music_for(zone->type()));
    }
}

void AudioManager::update_effects(const PlayerSnapshot& before, const PlayerSnapshot& now) {
    update_steps(before, now);
}

void AudioManager::update_steps(const PlayerSnapshot& before, const PlayerSnapshot& now) {
    const bool moving = before.pos_x != now.pos_x || before.pos_y != now.pos_y;

    if (moving && !steps_playing) {
        play_effect("steps", STEPS_CHANNEL, -1);  // -1 = loop hasta que se detenga
        steps_playing = true;

    } else if (!moving && steps_playing) {
        mixer.HaltChannel(STEPS_CHANNEL);
        steps_playing = false;
    }
}

void AudioManager::play_effect(const std::string& id, int channel, int loops) {
    try {
        mixer.PlayChannel(channel, catalog.effect(id), loops);
    } catch (const SDL2pp::Exception& e) {
        // Un sonido faltante (o sin canales libres), se catchea el error y continua la ejecución.
        std::cerr << "No se pudo reproducir el sonido '" << id << "': " << e.what() << '\n';
    }
}

void AudioManager::change_music_level(int delta) {
    level = std::clamp(level + delta, 0, MUSIC_LEVELS);
    music.set_volume(level * MIX_MAX_VOLUME / MUSIC_LEVELS);
}

int AudioManager::music_level() const { return level; }
