#ifndef SOUND_CATALOG_H
#define SOUND_CATALOG_H

#include <optional>
#include <string>
#include <unordered_map>

#include <SDL2pp/SDL2pp.hh>

#include "map/zone.h"

#include "protocol_enums.h"
#include "sound_manager.h"

enum class Listeners { NEARBY, EVERYONE, ACTOR_ONLY };

struct EventSound {
    std::string sound_effect_id;
    Listeners listeners;
};

class SoundCatalog {
public:
    explicit SoundCatalog(SoundManager& sounds);

    // Sonido cargado del efecto con ese id
    SDL2pp::Chunk& effect(const std::string& id) const;
    // Ruta de la musica de ese tipo de zona
    const std::string& music_for(ZoneType type) const;
    // Sonido del evento y quienes lo escuchan, nullopt si no tiene
    std::optional<EventSound> sound_effect_for(GameEventType event) const;
    // Carga todos los efectos al inicio para no trabar el juego despues
    void preload_sound_effects() const;

private:
    SoundManager& sounds;
    std::unordered_map<std::string, std::string> effects;
    std::unordered_map<ZoneType, std::string> music;
    std::unordered_map<GameEventType, EventSound> event_effects;
};

#endif
