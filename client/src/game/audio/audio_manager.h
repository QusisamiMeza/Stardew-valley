#ifndef AUDIO_MANAGER_H
#define AUDIO_MANAGER_H

#include <cstdint>
#include <optional>
#include <string>

#include <SDL2pp/SDL2pp.hh>

#include "../local_player.h"
#include "map/map.h"
#include "messages/game_events.h"
#include "messages/world_snapshot.h"

#include "music_player.h"
#include "sound_catalog.h"
#include "sound_manager.h"

class AudioManager {
public:
    AudioManager(SDL2pp::Mixer& mixer, const Map& map, uint32_t local_player_id);

    // Cambia la musica al cambiar de zona y maneja el sonido de pasos
    void update(const WorldSnapshot& snapshot);
    // Reproduce los sonidos de los eventos que el jugador local escucha
    void play_sound_effects_for(const GameEvents& tick_events);
    // Sube o baja el volumen de la musica en delta niveles
    void change_music_level(int delta);
    // Nivel actual del volumen de la musica
    int music_level() const;
    // Sube o baja el volumen de los efectos en delta niveles
    void change_sound_effects_level(int delta);
    // Nivel actual del volumen de los efectos
    int sound_effects_level() const;

    AudioManager(const AudioManager&) = delete;
    AudioManager& operator=(const AudioManager&) = delete;

private:
    SDL2pp::Mixer& mixer;
    SoundManager sounds;
    SoundCatalog catalog;
    MusicPlayer music;
    const Map& map;
    LocalPlayer local_player;
    std::optional<uint32_t> last_tick;
    std::optional<PlayerSnapshot> last_snapshot;
    bool steps_playing = false;
    int current_music_level = 0;
    int current_sound_effects_level = 0;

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
