#include "audio_manager.h"

#include <algorithm>
#include <iostream>

const int MUSIC_LEVELS = 16;
const int DEFAULT_MUSIC_LEVEL = 1;
const int SOUND_EFFECTS_LEVELS = 16;
const int DEFAULT_SOUND_EFFECTS_LEVEL = 8;

const int STEPS_CHANNEL = 0;
const int ALL_CHANNELS = -1;

// Distancia maxima, en tiles, a la que el jugador local escucha un evento.
const float HEARING_RADIUS_IN_TILES = 10.0f;

AudioManager::AudioManager(SDL2pp::Mixer& mixer, const Map& map, uint32_t local_player_id):
        mixer(mixer), catalog(sounds), music(mixer), map(map), local_player_id(local_player_id) {
    current_music_level = DEFAULT_MUSIC_LEVEL;
    music.set_volume(current_music_level * MIX_MAX_VOLUME / MUSIC_LEVELS);
    current_sound_effects_level = DEFAULT_SOUND_EFFECTS_LEVEL;
    mixer.SetVolume(-1, current_sound_effects_level * MIX_MAX_VOLUME / SOUND_EFFECTS_LEVELS);
    mixer.ReserveChannels(1);
    catalog.preload_sound_effects();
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

void AudioManager::play_sound_effects_for(const GameEvents& tick_events) {
    if (!last_snapshot) {
        return;
    }

    for (const GameEvent& event: tick_events.events) {
        const std::optional<EventSound> sound = catalog.sound_effect_for(event.type);
        if (sound && is_heard(event, sound->listeners, *last_snapshot)) {
            play_effect(sound->sound_effect_id);
        }
    }
}

bool AudioManager::is_heard(const GameEvent& event, Listeners listeners,
                            const PlayerSnapshot& local_player) const {
    switch (listeners) {
        case Listeners::NEARBY:
            return is_in_hearing_range(event, local_player);
        case Listeners::EVERYONE:
            return true;
        case Listeners::ACTOR_ONLY:
            return event.actor_id == local_player_id;
    }

    return false;
}

bool AudioManager::is_in_hearing_range(const GameEvent& event,
                                       const PlayerSnapshot& local_player) const {
    if (event.zone_id != local_player.zone_id) {
        return false;
    }

    const float distance_x = (static_cast<float>(event.tile_x) + 0.5f) - local_player.pos_x;
    const float distance_y = (static_cast<float>(event.tile_y) + 0.5f) - local_player.pos_y;

    return distance_x * distance_x + distance_y * distance_y <=
           HEARING_RADIUS_IN_TILES * HEARING_RADIUS_IN_TILES;
}

void AudioManager::play_effect(const std::string& id, int channel, int loops) {
    try {
        mixer.PlayChannel(channel, catalog.effect(id), loops);
    } catch (const SDL2pp::Exception& e) {
        std::cerr << "No se pudo reproducir el sonido '" << id << "': " << e.what() << '\n';
    }
}

void AudioManager::change_music_level(int delta) {
    current_music_level = std::clamp(current_music_level + delta, 0, MUSIC_LEVELS);
    music.set_volume(current_music_level * MIX_MAX_VOLUME / MUSIC_LEVELS);
}

int AudioManager::music_level() const { return current_music_level; }

void AudioManager::change_sound_effects_level(int delta) {
    current_sound_effects_level =
            std::clamp(current_sound_effects_level + delta, 0, SOUND_EFFECTS_LEVELS);
    mixer.SetVolume(ALL_CHANNELS,
                    current_sound_effects_level * MIX_MAX_VOLUME / SOUND_EFFECTS_LEVELS);
}

int AudioManager::sound_effects_level() const { return current_sound_effects_level; }
