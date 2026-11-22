#include "sound_catalog.h"

#include <iostream>
#include <stdexcept>

SoundCatalog::SoundCatalog(SoundManager& sounds):
        sounds(sounds),
        effects{
                {"steps", "audio/sounds/Steps.ogg"},
                {"water", "audio/sounds/water.wav"},
                {"plow", "audio/sounds/plow.wav"},
                {"mine", "audio/sounds/mine.ogg"},
                {"hit", "audio/sounds/hit.wav"},
                {"monsterdead", "audio/sounds/monsterdead.wav"},
                {"mine_break", "audio/sounds/mine_break.ogg"},
                {"harvest", "audio/sounds/harvest.wav"},
                {"purchase", "audio/sounds/purchaseRepeat.wav"},
                {"chicken", "audio/sounds/chicken.wav"},
                {"cow", "audio/sounds/cow.wav"},
                {"thunder", "audio/sounds/thunder.wav"},
                {"receive_gift", "audio/sounds/receive_gift.wav"},
                {"new_day", "audio/sounds/new_day.wav"},
                {"faint", "audio/sounds/faint.wav"},
                {"time_running_out", "audio/sounds/time_running_out.wav"},
                {"set_complete", "audio/sounds/set_complete.wav"},
                {"win", "audio/sounds/stadium_cheer.wav"},
        },
        music{
                {ZoneType::FARM, "audio/music/farm.mp3"},
                {ZoneType::BARN, "audio/music/farm.mp3"},
                {ZoneType::HOUSE, "audio/music/cabin.mp3"},
                {ZoneType::TOWN, "audio/music/town.mp3"},
                {ZoneType::DUNGEON, "audio/music/dungeon.mp3"},
                {ZoneType::COMMUNITY_CENTER, "audio/music/cc.mp3"},
        },
        event_effects{
                {GameEventType::SOIL_TILLED, {"plow", Listeners::NEARBY}},
                {GameEventType::SOIL_WATERED, {"water", Listeners::NEARBY}},
                {GameEventType::ROCK_HIT, {"mine", Listeners::NEARBY}},
                {GameEventType::ROCK_BROKEN, {"mine_break", Listeners::NEARBY}},
                {GameEventType::ENEMY_HIT, {"hit", Listeners::NEARBY}},
                {GameEventType::ENEMY_KILLED, {"monsterdead", Listeners::NEARBY}},
                {GameEventType::CROP_HARVESTED, {"harvest", Listeners::NEARBY}},
                {GameEventType::MILK_COLLECTED, {"cow", Listeners::NEARBY}},
                {GameEventType::EGG_COLLECTED, {"chicken", Listeners::NEARBY}},
                {GameEventType::GIFT_RECEIVED, {"receive_gift", Listeners::NEARBY}},
                {GameEventType::BUNDLE_COMPLETED, {"set_complete", Listeners::EVERYONE}},
                {GameEventType::DAY_STARTED, {"new_day", Listeners::EVERYONE}},
                {GameEventType::GAME_WON, {"win", Listeners::EVERYONE}},
                {GameEventType::PLAYER_FAINTED, {"faint", Listeners::ACTOR_ONLY}},
        } {}

SDL2pp::Chunk& SoundCatalog::effect(const std::string& id) const {
    const auto it = effects.find(id);
    if (it == effects.end()) {
        throw std::runtime_error("Sonido desconocido en el catalogo: " + id);
    }

    return sounds.load(it->second);
}

const std::string& SoundCatalog::music_for(ZoneType type) const {
    const auto it = music.find(type);
    if (it == music.end()) {
        throw std::runtime_error("Zona sin musica en el catalogo");
    }

    return it->second;
}

std::optional<EventSound> SoundCatalog::sound_effect_for(GameEventType event) const {
    const auto it = event_effects.find(event);
    if (it == event_effects.end()) {
        return std::nullopt;
    }

    return it->second;
}

void SoundCatalog::preload_sound_effects() const {
    for (const auto& [id, path]: effects) {
        try {
            sounds.load(path);
        } catch (const SDL2pp::Exception& e) {
            std::cerr << "No se pudo precargar el sonido '" << id << "': " << e.what() << '\n';
        }
    }
}
