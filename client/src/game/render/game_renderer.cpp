#include "game_renderer.h"

#include <algorithm>
#include <string>
#include <vector>

#include "../../constants.h"

namespace {
void draw(SDL2pp::Renderer& renderer, const Drawable& d) {
    for (const Layer& layer: d.layers) {
        const int w = static_cast<int>(layer.src.w * SPRITE_SCALE * layer.scale);
        const int h = static_cast<int>(layer.src.h * SPRITE_SCALE * layer.scale);
        int x = layer.offset.x * SPRITE_SCALE;
        const int y = layer.offset.y * SPRITE_SCALE;
        if (d.flip == SDL_FLIP_HORIZONTAL) {
            x = d.dst.w - x - w;
        }
        const SDL2pp::Rect dst(d.dst.x + x, d.dst.y + y, w, h);
        layer.texture->SetColorMod(layer.tint.r, layer.tint.g, layer.tint.b);
        const double angle = (d.flip == SDL_FLIP_HORIZONTAL) ? -layer.angle : layer.angle;
        const SDL2pp::Point pivot(w / 2, h);
        renderer.Copy(*layer.texture, layer.src, dst, angle, pivot, d.flip);
        layer.texture->SetColorMod(255, 255, 255);
    }
}

}  // namespace

GameRenderer::GameRenderer(SDL2pp::Renderer& renderer, const Map& map, uint32_t local_player_id):
        renderer(renderer),
        textures(renderer),
        sprites(textures),
        animal_renderer(sprites),
        crop_renderer(sprites),
        enemy_renderer(sprites),
        projectile_renderer(sprites),
        mineral_renderer(sprites),
        text(renderer, std::string(ASSETS_PATH) + "/game_fonts/pixelmix.ttf", 16),
        chat_box(text),
        inventory_bar(sprites, text),
        hud(sprites, text),
        player_sprite(sprites),
        map_renderer(renderer, map, sprites),
        local_player_id(local_player_id),
        map(map),
        settings_menu(textures.load("sprites/menu/menu_panel.png"),
                      textures.load("sprites/hud/gear_cream.png"),
                      textures.load("sprites/hud/minus.png"), textures.load("sprites/hud/plus.png"),
                      textures.load("sprites/menu/menu_slot.png"),
                      textures.load("sprites/hud/close.png"), text),
        bundle_panel(textures.load("sprites/menu/menu_panel.png"),
                     textures.load("sprites/menu/menu_slot.png"),
                     textures.load("sprites/hud/minus.png"), textures.load("sprites/hud/plus.png"),
                     textures.load("sprites/hud/close.png"), text) {}

std::optional<PlayerSnapshot> GameRenderer::local_player(const WorldSnapshot& snapshot) const {
    const auto it = std::find_if(
            snapshot.players.begin(), snapshot.players.end(),
            [this](const PlayerSnapshot& player) { return player.player_id == local_player_id; });
    if (it == snapshot.players.end()) {
        return std::nullopt;
    }
    return *it;
}

void GameRenderer::render(const WorldSnapshot& snapshot, const Inventory& inventory,
                          const CommunityCenterStatus& community) {
    const uint32_t now = SDL_GetTicks();

    renderer.SetDrawColor(0, 0, 0, 255);
    renderer.Clear();

    const std::optional<PlayerSnapshot> player_current = local_player(snapshot);
    const Zone* zone = player_current ? map.find_zone(player_current->zone_id) : nullptr;
    if (zone != nullptr) {
        const SDL2pp::Point view = renderer.GetOutputSize();
        camera.center_on(player_current->pos_x, player_current->pos_y, view.x, view.y,
                         zone->width(), zone->height());
    }
    const uint16_t zone_id = player_current ? player_current->zone_id : 0;

    map_renderer.draw_background(zone_id, camera);

    std::vector<Drawable> drawables;
    std::vector<Drawable> overlays;
    for (const PlayerSnapshot& player: snapshot.players) {
        if (player.zone_id != zone_id) {
            continue;
        }
        drawables.push_back(player_sprite.make_drawable(camera, player, now));
    }

    map_renderer.collect_objects(zone_id, camera, drawables);
    map_renderer.collect_entities(zone_id, camera, drawables, overlays);

    if (zone != nullptr && zone->type() == ZoneType::FARM) {
        crop_renderer.collect(snapshot.modified_tiles, camera, drawables, overlays);
    }

    if (zone != nullptr && zone->type() == ZoneType::BARN) {
        animal_renderer.collect(snapshot.animals, camera, drawables);
    }

    if (zone != nullptr && zone->type() == ZoneType::DUNGEON) {
        mineral_renderer.collect(snapshot.minerals, zone_id, camera, drawables);
        enemy_renderer.collect(snapshot.enemies, zone_id, camera, now, drawables);
        projectile_renderer.collect(snapshot.projectiles, zone_id, camera, drawables);
    }

    std::stable_sort(drawables.begin(), drawables.end(), [](const Drawable& a, const Drawable& b) {
        if (a.on_ground != b.on_ground) {
            return a.on_ground;
        }
        return a.sort_y < b.sort_y;
    });

    for (const Drawable& d: drawables) {
        draw(renderer, d);
    }
    for (const Drawable& d: overlays) {
        draw(renderer, d);
    }

    if (zone != nullptr) {
        day_night.draw(renderer, snapshot.game_time_minutes, zone->type());
    }

    inventory_bar.draw(renderer, inventory);
    if (player_current) {
        hud.draw(renderer, *player_current, snapshot.game_time_minutes, snapshot.current_day);
    }

    if (zone == nullptr || zone->type() != ZoneType::COMMUNITY_CENTER) {
        bundle_panel.close();
    }
    bundle_panel.draw(renderer, community);

    chat_box.draw(renderer);
    settings_menu.draw(renderer);
    renderer.Present();
}

const Camera& GameRenderer::get_camera() const { return camera; }

ChatBox& GameRenderer::chat() { return chat_box; }

BundlePanel& GameRenderer::bundles() { return bundle_panel; }

SettingsMenu& GameRenderer::settings() { return settings_menu; }

bool GameRenderer::is_npc_at(const WorldSnapshot& snapshot, const WorldPoint& point) const {
    const std::optional<PlayerSnapshot> player = local_player(snapshot);
    return player && map_renderer.is_npc_at(player->zone_id, point.x, point.y);
}

bool GameRenderer::is_animal_at(const WorldSnapshot& snapshot, const WorldPoint& point) const {
    const std::optional<PlayerSnapshot> player = local_player(snapshot);
    if (!player) {
        return false;
    }
    const Zone* zone = map.find_zone(player->zone_id);
    return zone != nullptr && zone->type() == ZoneType::BARN &&
           animal_renderer.is_animal_at(snapshot.animals, point);
}

std::optional<BundleType> GameRenderer::bundle_at(const WorldSnapshot& snapshot,
                                                  const WorldPoint& point) const {
    const std::optional<PlayerSnapshot> player = local_player(snapshot);
    if (!player) {
        return std::nullopt;
    }
    return map_renderer.bundle_at(player->zone_id, point.x, point.y);
}
