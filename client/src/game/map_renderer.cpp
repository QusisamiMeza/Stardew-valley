#include "map_renderer.h"

#include <algorithm>
#include <iostream>
#include <utility>

#include "../constants.h"

namespace {
struct Cell {
    int col;
    int row;
};

// provisional hasta hacer el autotile
Cell cell_for(const std::string& tile_id) {
    if (tile_id == "dirt")
        return {1, 2};  // centro del parche de tierra
    if (tile_id == "path")
        return {1, 1};  // tierra marron del camino
    if (tile_id == "water")
        return {1, 0};  // agua lisa
    if (tile_id == "sand")
        return {0, 0};  // provisional: revisar a ojo
    return {0, 0};      // grass y cualquier otro
}
}  // namespace

MapRenderer::MapRenderer(SDL2pp::Renderer& renderer, const Map& map): renderer(renderer), map(map) {
    load_tile_textures();
}

void MapRenderer::load_tile_textures() {
    for (const Tile& tile: map.palette()) {
        if (tile.asset_path.empty() || tile_textures.count(tile.asset_path) > 0) {
            continue;
        }
        const std::string full_path = std::string(ASSETS_PATH) + "/" + tile.asset_path;

        try {
            tile_textures.emplace(tile.asset_path, SDL2pp::Texture(renderer, full_path));
        } catch (const std::exception& e) {
            std::cerr << "No se pudo cargar el tile '" << tile.id << "': " << e.what() << '\n';
        }
    }
}

// modificar cuando se haga el autotile
SDL2pp::Rect MapRenderer::source_rect_for(const Tile& tile) const {
    const Cell cell = cell_for(tile.id);
    return SDL2pp::Rect(cell.col * TILE_SIZE, cell.row * TILE_SIZE, TILE_SIZE, TILE_SIZE);
}

SDL2pp::Texture& MapRenderer::bake_zone(const Zone& zone) {
    const int width_px = zone.width() * TILE_SIZE;
    const int height_px = zone.height() * TILE_SIZE;

    SDL2pp::Texture baked(renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, width_px,
                          height_px);

    renderer.SetTarget(baked);
    renderer.SetDrawColor(
            255, 0, 255,
            255);  // color magenta para ver si falta un asset, cambiar al final por negro
    renderer.Clear();

    for (uint16_t y = 0; y < zone.height(); ++y) {
        for (uint16_t x = 0; x < zone.width(); ++x) {
            if (!zone.has_tile_at(x, y, TileLayer::BACKGROUND)) {
                continue;
            }

            const Tile& tile = zone.tile_at(x, y, TileLayer::BACKGROUND);
            auto texture = tile_textures.find(tile.asset_path);
            if (texture == tile_textures.end()) {
                continue;
            }
            const SDL2pp::Rect src = source_rect_for(tile);
            const SDL2pp::Rect dst(x * TILE_SIZE, y * TILE_SIZE, TILE_SIZE, TILE_SIZE);
            renderer.Copy(texture->second, src, dst);
        }
    }

    renderer.SetTarget();

    auto inserted = baked_zones.emplace(zone.id(), std::move(baked));
    return inserted.first->second;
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
