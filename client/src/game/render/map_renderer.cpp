#include "map_renderer.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <map>
#include <string>
#include <utility>

#include "../../constants.h"
#include "map/entity_spawn.h"

#include "protocol_enums.h"

namespace {
constexpr float NPC_HALF_WIDTH = 0.5f;
constexpr float NPC_ABOVE_CENTER = 1.5f;
constexpr float NPC_BELOW_CENTER = 0.5f;

constexpr float EMOTE_HEIGHT = 2.0f;
constexpr float EMOTE_HALF_SIZE = 0.5f;

constexpr float PORTAL_INDICATOR_HEIGHT = 1.0f;
constexpr uint32_t PORTAL_INDICATOR_FRAME_MS = 150;

const std::map<EntityKind, std::string> EMOTE_OF_KIND = {
        {EntityKind::NPC, "emote_npc"},
        {EntityKind::BUNDLE, "emote_exclamation"},
};

const std::map<std::string, BundleType> BUNDLE_OF_LABEL = {
        {BUNDLE_CROPS_LABEL, BundleType::CROPS},
        {BUNDLE_METALS_LABEL, BundleType::METALS},
        {BUNDLE_ANIMAL_PRODUCTS_LABEL, BundleType::ANIMAL_PRODUCTS},
        {BUNDLE_COMBAT_LABEL, BundleType::COMBAT},
        {BUNDLE_MONEY_LABEL, BundleType::MONEY},
};

}  // namespace


MapRenderer::MapRenderer(SDL2pp::Renderer& renderer, const Map& map, SpriteCatalog& sprites):
        renderer(renderer),
        map(map),
        sprites(sprites),
        animations{{"portal_indicator", Animation({0, 1, 2, 3}, PORTAL_INDICATOR_FRAME_MS)}} {}

SDL2pp::Texture& MapRenderer::bake_zone(const Zone& zone) {
    const int width_px = zone.width() * TILE_SIZE;
    const int height_px = zone.height() * TILE_SIZE;

    SDL2pp::Texture baked(renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, width_px,
                          height_px);

    renderer.SetTarget(baked);
    renderer.SetDrawColor(255, 0, 255, 255);
    renderer.Clear();

    bake_background(zone);
    bake_decoration(zone);

    renderer.SetTarget();

    auto inserted = baked_zones.emplace(zone.id(), std::move(baked));
    return inserted.first->second;
}

void MapRenderer::bake_background(const Zone& zone) {
    for (uint16_t y = 0; y < zone.height(); ++y) {
        for (uint16_t x = 0; x < zone.width(); ++x) {
            const Tile& ground = zone.tile_at(x, y, TileLayer::BACKGROUND);
            const Layer ground_layer = sprites.frame(ground.id);
            const SDL2pp::Rect ground_dst(x * TILE_SIZE, y * TILE_SIZE, TILE_SIZE, TILE_SIZE);
            renderer.Copy(*ground_layer.texture, ground_layer.src, ground_dst);

            if (!zone.has_tile_at(x, y, TileLayer::WALL)) {
                continue;
            }

            const Tile& wall = zone.tile_at(x, y, TileLayer::WALL);
            const Layer wall_layer = sprites.frame(wall.id);
            const SDL2pp::Rect wall_dst(x * TILE_SIZE, (y + 1) * TILE_SIZE - wall_layer.src.h,
                                        wall_layer.src.w, wall_layer.src.h);
            renderer.Copy(*wall_layer.texture, wall_layer.src, wall_dst);
        }
    }
}

void MapRenderer::bake_decoration(const Zone& zone) {
    for (uint16_t y = 0; y < zone.height(); ++y) {
        for (uint16_t x = 0; x < zone.width(); ++x) {
            if (!zone.has_tile_at(x, y, TileLayer::DECORATION)) {
                continue;  // celda sin ancla de decoración
            }

            const Tile& decoration = zone.tile_at(x, y, TileLayer::DECORATION);
            const Layer decoration_layer = sprites.frame(decoration.id);
            const int base_y = (y + decoration.footprint_h) * TILE_SIZE;
            const int center_x = x * TILE_SIZE + decoration.footprint_w * TILE_SIZE / 2;
            const SDL2pp::Rect decoration_dst(center_x - decoration_layer.src.w / 2,
                                              base_y - decoration_layer.src.h,
                                              decoration_layer.src.w, decoration_layer.src.h);
            renderer.Copy(*decoration_layer.texture, decoration_layer.src, decoration_dst);
        }
    }
}

void MapRenderer::draw_background(uint16_t zone_id, const Camera& camera) {
    auto baked = baked_zones.find(zone_id);
    if (baked == baked_zones.end()) {
        const Zone* zone = map.find_zone(zone_id);
        if (zone == nullptr) {
            return;
        }
        bake_zone(*zone);
        baked = baked_zones.find(zone_id);
    }

    SDL2pp::Texture& photo = baked->second;
    const SDL2pp::Point origin = camera.world_to_screen(0, 0);
    const SDL2pp::Rect dst(origin.x, origin.y, photo.GetWidth() * SPRITE_SCALE,
                           photo.GetHeight() * SPRITE_SCALE);
    renderer.Copy(photo, SDL2pp::NullOpt, dst);
}

void MapRenderer::collect_objects(uint16_t zone_id, const Camera& camera,
                                  std::vector<Drawable>& out) {
    const Zone* zone = map.find_zone(zone_id);
    if (zone == nullptr) {
        return;
    }

    for (uint16_t y = 0; y < zone->height(); ++y) {
        for (uint16_t x = 0; x < zone->width(); ++x) {
            if (!zone->has_tile_at(x, y, TileLayer::FOREGROUND)) {
                continue;  // celda sin objeto
            }
            const Tile& tile = zone->tile_at(x, y, TileLayer::FOREGROUND);

            // los pies del objeto: borde inferior, centrado en su huella
            const float base_x = x + tile.footprint_w / 2.0f;
            const float base_y = static_cast<float>(y + tile.footprint_h);

            out.push_back(sprites.make_static(tile.id, base_x, base_y, camera));
        }
    }
}

void MapRenderer::collect_entities(uint16_t zone_id, const Camera& camera, uint32_t now,
                                   std::vector<Drawable>& out, std::vector<Drawable>& overlays) {
    const Zone* zone = map.find_zone(zone_id);
    if (zone == nullptr) {
        return;
    }

    for (const EntitySpawn& entity: zone->entities()) {
        const float feet_y = entity.y + 0.5f;

        if (entity.kind == EntityKind::PORTAL) {
            const int column = animations.at("portal_indicator").frame_at(now);
            overlays.push_back(sprites.make_frame("portal_indicator", column, entity.x,
                                                  feet_y - PORTAL_INDICATOR_HEIGHT, camera));
        }

        if (entity.asset_path.empty()) {
            continue;  // spawn point, portales invisibles
        }

        Drawable drawable = sprites.make_static(entity.asset_path, entity.x, feet_y, camera);
        drawable.on_ground = entity.kind == EntityKind::BED || entity.kind == EntityKind::PORTAL ||
                             entity.kind == EntityKind::TRAP;
        out.push_back(drawable);

        const auto emote = EMOTE_OF_KIND.find(entity.kind);
        if (emote != EMOTE_OF_KIND.end()) {
            overlays.push_back(
                    sprites.make_static(emote->second, entity.x, feet_y - EMOTE_HEIGHT, camera));
        }
    }
}

bool MapRenderer::is_npc_at(uint16_t zone_id, float x, float y) const {
    const Zone* zone = map.find_zone(zone_id);
    if (zone == nullptr) {
        return false;
    }

    const auto& entities = zone->entities();
    return std::any_of(entities.begin(), entities.end(), [x, y](const EntitySpawn& entity) {
        return entity.kind == EntityKind::NPC && std::abs(x - entity.x) <= NPC_HALF_WIDTH &&
               y >= entity.y - NPC_ABOVE_CENTER && y <= entity.y + NPC_BELOW_CENTER;
    });
}

std::optional<BundleType> MapRenderer::bundle_at(uint16_t zone_id, float x, float y) const {
    const Zone* zone = map.find_zone(zone_id);
    if (zone == nullptr) {
        return std::nullopt;
    }

    for (const EntitySpawn& entity: zone->entities()) {
        if (entity.kind != EntityKind::BUNDLE) {
            continue;
        }

        const float emote_bottom = entity.y + 0.5f - EMOTE_HEIGHT;
        const bool inside = std::abs(x - entity.x) <= EMOTE_HALF_SIZE &&
                            y >= emote_bottom - 2 * EMOTE_HALF_SIZE && y <= emote_bottom;
        const auto bundle = BUNDLE_OF_LABEL.find(entity.label);
        if (inside && bundle != BUNDLE_OF_LABEL.end()) {
            return bundle->second;
        }
    }
    return std::nullopt;
}

bool MapRenderer::is_chest_at(uint16_t zone_id, float x, float y) const {
    const Zone* zone = map.find_zone(zone_id);
    if (zone == nullptr) {
        return false;
    }

    const auto& entities = zone->entities();
    return std::any_of(entities.begin(), entities.end(), [x, y](const EntitySpawn& entity) {
        return entity.kind == EntityKind::CHEST && std::floor(x) == std::floor(entity.x) &&
               std::floor(y) == std::floor(entity.y);
    });
}
