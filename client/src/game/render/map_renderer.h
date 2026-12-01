#ifndef MAP_RENDERER_H
#define MAP_RENDERER_H

#include <cstdint>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "../sprites/animator.h"
#include "../sprites/sprite_catalog.h"
#include "map/map.h"
#include "map/tile.h"
#include "map/zone.h"

#include "camera.h"
#include "drawable.h"
#include "protocol_enums.h"

class MapRenderer {
public:
    MapRenderer(SDL2pp::Renderer& renderer, const Map& map, SpriteCatalog& sprites);

    // Dibuja el suelo y las decoraciones de la zona
    void draw_background(uint16_t zone_id, const Camera& camera);
    // Agrega los objetos fijos del mapa a out
    void collect_objects(uint16_t zone_id, const Camera& camera, std::vector<Drawable>& out);
    // Agrega NPCs, portales y carteles a out y sus emotes a overlays
    void collect_entities(uint16_t zone_id, const Camera& camera, uint32_t now,
                          std::vector<Drawable>& out, std::vector<Drawable>& overlays);
    // true si hay un NPC en (x, y)
    bool is_npc_at(uint16_t zone_id, float x, float y) const;
    // true si hay un cofre del mapa en (x, y)
    bool is_chest_at(uint16_t zone_id, float x, float y) const;
    // Mision cuyo cartel esta en (x, y), nullopt si no hay
    std::optional<BundleType> bundle_at(uint16_t zone_id, float x, float y) const;

    MapRenderer(const MapRenderer&) = delete;
    MapRenderer& operator=(const MapRenderer&) = delete;

private:
    SDL2pp::Renderer& renderer;
    const Map& map;
    SpriteCatalog& sprites;
    AnimationSet animations;

    std::unordered_map<uint16_t, SDL2pp::Texture> baked_zones;

    SDL2pp::Texture& bake_zone(const Zone& zone);
    // Dibujan sobre el target actual: suelo y paredes, y después las decoraciones
    void bake_background(const Zone& zone);
    void bake_decoration(const Zone& zone);
};

#endif  // MAP_RENDERER_H
