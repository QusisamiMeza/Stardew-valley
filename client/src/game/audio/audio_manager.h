#ifndef AUDIO_MANAGER_H
#define AUDIO_MANAGER_H

#include <cstdint>
#include <optional>
#include <string>

#include <SDL2pp/SDL2pp.hh>

#include "map/map.h"
#include "messages/game_events.h"
#include "messages/world_snapshot.h"

#include "music_player.h"
#include "sound_catalog.h"
#include "sound_manager.h"

class AudioManager {
public:
    AudioManager(SDL2pp::Mixer& mixer, const Map& map, uint32_t local_player_id);

    void update(const WorldSnapshot& snapshot);
    void play_sound_effects_for(const GameEvents& tick_events);
    void change_music_level(int delta);
    int music_level() const;
    void change_sound_effects_level(int delta);
    int sound_effects_level() const;

    AudioManager(const AudioManager&) = delete;
    AudioManager& operator=(const AudioManager&) = delete;

private:
    SDL2pp::Mixer& mixer;
    SoundManager sounds;
    SoundCatalog catalog;
    MusicPlayer music;
    const Map& map;
    uint32_t local_player_id;
    std::optional<uint32_t> last_tick;
    std::optional<PlayerSnapshot> last_snapshot;
    bool steps_playing = false;
    int current_music_level = 0;
    int current_sound_effects_level = 0;

    std::optional<PlayerSnapshot> find_snapshot(const WorldSnapshot& snapshot) const;
    void update_music(const PlayerSnapshot& now);
    void update_effects(const PlayerSnapshot& before, const PlayerSnapshot& now);
    void update_steps(const PlayerSnapshot& before, const PlayerSnapshot& now);
    // True si el jugador local escucha el evento, segun quienes deben escucharlo.
    bool is_heard(const GameEvent& event, Listeners listeners,
                  const PlayerSnapshot& local_player) const;
    bool is_in_hearing_range(const GameEvent& event, const PlayerSnapshot& local_player) const;
    void play_effect(const std::string& id, int channel = -1, int loops = 0);
};

#endif
