#include "sound_catalog.h"

#include <stdexcept>

SoundCatalog::SoundCatalog(SoundManager& sounds):
        sounds(sounds),
        effects{
                {"water", "audio/sounds/water.wav"},
                {"plow", "audio/sounds/plow.wav"},
                {"mine", "audio/sounds/mine.ogg"},
                {"purchase", "audio/sounds/purchaseRepeat.wav"},
                {"steps", "audio/sounds/Steps.ogg"},
        },
        music{
                {ZoneType::FARM, "audio/music/farm.mp3"},
                {ZoneType::BARN, "audio/music/farm.mp3"},
                {ZoneType::HOUSE, "audio/music/cabin.mp3"},
                {ZoneType::TOWN, "audio/music/town.mp3"},
                {ZoneType::DUNGEON, "audio/music/dungeon.mp3"},
                //{ZoneType::COMMUNITY_CENTER, "audio/music/cc.mp3"},
        },
        tool_effects{
                {ItemType::WATERING_CAN, "water"},
                {ItemType::HOE, "plow"},
                {ItemType::PICKAXE, "mine"},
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

std::optional<std::string> SoundCatalog::effect_for(ItemType tool) const {
    const auto it = tool_effects.find(tool);
    if (it == tool_effects.end()) {
        return std::nullopt;
    }

    return it->second;
}
