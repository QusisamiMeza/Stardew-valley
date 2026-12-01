#include "game_renderer.h"

#include <algorithm>
#include <cmath>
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

constexpr float PLAYER_HALF_WIDTH = 0.5f;
constexpr float PLAYER_HEIGHT = 2.0f;

}  // namespace

GameRenderer::GameRenderer(SDL2pp::Renderer& renderer, const Map& map, const std::string& map_name,
                           uint32_t local_player_id):
        renderer(renderer),
        textures(renderer),
        sprites(textures),
        animal_renderer(sprites),
        crop_renderer(sprites),
        enemy_renderer(sprites),
        projectile_renderer(sprites),
        trap_renderer(sprites),
        mineral_renderer(sprites),
        object_renderer(sprites),
        text(renderer, std::string(ASSETS_PATH) + "/game_fonts/pixelmix.ttf", 16),
        name_tags(text),
        chat_box(text),
        slot_painter(sprites, text),
        inventory_bar(slot_painter),
        hud(sprites, text),
        player_sprite(sprites),
        map_renderer(renderer, map, sprites),
        local_player(local_player_id),
        map(map),
        settings_menu(textures.load("sprites/menu/menu_panel.png"),
                      textures.load("sprites/hud/gear_cream.png"),
                      textures.load("sprites/hud/minus.png"), textures.load("sprites/hud/plus.png"),
                      textures.load("sprites/menu/menu_slot.png"),
                      textures.load("sprites/hud/close.png"), text),
        bundle_panel(textures.load("sprites/menu/menu_panel.png"),
                     textures.load("sprites/menu/menu_slot.png"),
                     textures.load("sprites/hud/minus.png"), textures.load("sprites/hud/plus.png"),
                     textures.load("sprites/hud/close.png"), text),
        chest_panel(textures.load("sprites/menu/menu_panel.png"),
                    textures.load("sprites/hud/close.png"), slot_painter, text),
        victory_screen(textures.load("sprites/victory_screen/victoria_logo.png"),
                       textures.load("sprites/menu/menu_slot.png"), text),
        day_end_screen(textures.load("sprites/menu/menu_slot.png"), text),
        world_map_data(map_name),
        map_players(map, world_map_data, name_tags, local_player.id()),
        map_landmarks(map, world_map_data, text),
        world_map_panel(textures.load("sprites/world_map/hoja_crema.png"),
                        textures.load("sprites/world_map/planet.png"),
                        textures.load("sprites/hud/close.png"), text, textures, world_map_data,
                        map_players, map_landmarks),
        death_screen(text) {}

void GameRenderer::render(const WorldSnapshot& snapshot, const Inventory& inventory,
                          const CommunityCenterStatus& community) {
    const uint32_t now = SDL_GetTicks();

    renderer.SetDrawColor(0, 0, 0, 255);
    renderer.Clear();

    const std::optional<PlayerSnapshot> me = local_player.find_in(snapshot);
    const Zone* zone = me ? map.find_zone(me->zone_id) : nullptr;
    const uint16_t zone_id = me ? me->zone_id : 0;
    if (zone != nullptr) {
        const SDL2pp::Point view = renderer.GetOutputSize();
        camera.center_on(me->pos_x, me->pos_y, view.x, view.y, zone->width(), zone->height());
    }

    if (gift_prompt.close_if_target_left(snapshot.players, zone_id)) {
        chat_box.add(ChatMessage{ChatMessageType::SYSTEM_INFO, "Regalo", "",
                                 "Regalo cancelado: el jugador ya no esta."});
    }

    draw_world(snapshot, zone, zone_id, now);
    draw_ui(snapshot, inventory, community, me, zone, now);
    renderer.Present();
}

void GameRenderer::draw_world(const WorldSnapshot& snapshot, const Zone* zone, uint16_t zone_id,
                              uint32_t now) {
    map_renderer.draw_background(zone_id, camera);

    std::vector<Drawable> drawables;
    std::vector<Drawable> overlays;
    collect_players(snapshot, zone_id, now, drawables, overlays);
    map_renderer.collect_objects(zone_id, camera, drawables);
    map_renderer.collect_entities(zone_id, camera, now, drawables, overlays);
    object_renderer.collect(snapshot.objects, zone_id, camera, drawables);
    if (zone != nullptr) {
        collect_zone_specific(snapshot, *zone, now, drawables, overlays);
    }

    // primero lo que está en el piso; el resto, de arriba hacia abajo en pantalla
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
    draw_player_names(snapshot, zone_id);
}

void GameRenderer::collect_players(const WorldSnapshot& snapshot, uint16_t zone_id, uint32_t now,
                                   std::vector<Drawable>& drawables,
                                   std::vector<Drawable>& overlays) {
    for (const PlayerSnapshot& player: snapshot.players) {
        if (player.zone_id != zone_id) {
            continue;
        }
        drawables.push_back(player_sprite.make_drawable(camera, player, now));
        if (gift_prompt.target() == player.player_id) {
            overlays.push_back(sprites.make_static("emote_gift", player.pos_x,
                                                   player.pos_y - PLAYER_HEIGHT, camera));
        }
    }
}

void GameRenderer::collect_zone_specific(const WorldSnapshot& snapshot, const Zone& zone,
                                         uint32_t now, std::vector<Drawable>& drawables,
                                         std::vector<Drawable>& overlays) {
    const uint16_t zone_id = zone.id();
    if (zone.type() == ZoneType::FARM) {
        crop_renderer.collect(snapshot.modified_tiles, camera, drawables, overlays);
    }
    if (zone.type() == ZoneType::BARN) {
        animal_renderer.collect(snapshot.animals, camera, drawables, overlays);
    }
    if (zone.type() == ZoneType::DUNGEON) {
        mineral_renderer.collect(snapshot.minerals, zone_id, camera, drawables);
        trap_renderer.collect(snapshot.traps, zone_id, camera, drawables);
        enemy_renderer.collect(snapshot.enemies, zone_id, camera, now, drawables);
        projectile_renderer.collect(snapshot.projectiles, zone_id, camera, drawables);
    }
}

void GameRenderer::draw_ui(const WorldSnapshot& snapshot, const Inventory& inventory,
                           const CommunityCenterStatus& community,
                           const std::optional<PlayerSnapshot>& me, const Zone* zone,
                           uint32_t now) {
    inventory_bar.draw(renderer, inventory, gift_prompt.is_active() || chest_panel.is_open());
    if (me) {
        hud.draw(renderer, *me, snapshot.game_time_minutes, snapshot.current_day);
    }

    // los paneles se cierran solos si el jugador sale de la zona donde se abren
    if (zone == nullptr || zone->type() != ZoneType::COMMUNITY_CENTER) {
        bundle_panel.close();
    }
    bundle_panel.draw(renderer, community);
    if (zone == nullptr || zone->type() != ZoneType::HOUSE) {
        chest_panel.close();
    }
    chest_panel.draw(renderer);

    const bool local_fainted = me && me->is_fainted;
    death_screen.update(local_fainted, snapshot.is_day_ending, now);
    death_screen.draw(renderer);
    chat_box.draw(renderer);
    world_map_panel.draw(renderer, snapshot.players);
    settings_menu.draw(renderer);
    day_end_screen.update(snapshot.is_day_ending, snapshot.current_day);
    day_end_screen.draw(renderer);
    victory_screen.draw(renderer);
}

const Camera& GameRenderer::get_camera() const { return camera; }

ChatBox& GameRenderer::chat() { return chat_box; }

BundlePanel& GameRenderer::bundles() { return bundle_panel; }

SettingsMenu& GameRenderer::settings() { return settings_menu; }

bool GameRenderer::is_npc_at(const WorldSnapshot& snapshot, const WorldPoint& point) const {
    const std::optional<PlayerSnapshot> player = local_player.find_in(snapshot);
    return player && map_renderer.is_npc_at(player->zone_id, point.x, point.y);
}

bool GameRenderer::is_animal_at(const WorldSnapshot& snapshot, const WorldPoint& point) const {
    const std::optional<PlayerSnapshot> player = local_player.find_in(snapshot);
    if (!player) {
        return false;
    }
    const Zone* zone = map.find_zone(player->zone_id);
    return zone != nullptr && zone->type() == ZoneType::BARN &&
           animal_renderer.is_animal_at(snapshot.animals, point);
}

GiftPrompt& GameRenderer::gift() { return gift_prompt; }

std::optional<uint32_t> GameRenderer::player_at(const WorldSnapshot& snapshot,
                                                const WorldPoint& point) const {
    const std::optional<PlayerSnapshot> me = local_player.find_in(snapshot);
    if (!me) {
        return std::nullopt;
    }
    for (const PlayerSnapshot& other: snapshot.players) {
        if (local_player.is(other.player_id) || other.zone_id != me->zone_id) {
            continue;
        }
        if (std::abs(point.x - other.pos_x) <= PLAYER_HALF_WIDTH &&
            point.y >= other.pos_y - PLAYER_HEIGHT && point.y <= other.pos_y) {
            return other.player_id;
        }
    }
    return std::nullopt;
}

std::optional<BundleType> GameRenderer::bundle_at(const WorldSnapshot& snapshot,
                                                  const WorldPoint& point) const {
    const std::optional<PlayerSnapshot> player = local_player.find_in(snapshot);
    if (!player) {
        return std::nullopt;
    }
    return map_renderer.bundle_at(player->zone_id, point.x, point.y);
}

std::optional<uint8_t> GameRenderer::inventory_slot_at(const Inventory& inventory, int x,
                                                       int y) const {
    return inventory_bar.slot_at(renderer.GetOutputSize(), static_cast<int>(inventory.slots.size()),
                                 x, y);
}

bool GameRenderer::is_ready_crop_at(const WorldSnapshot& snapshot, const WorldPoint& point) const {
    const std::optional<PlayerSnapshot> player = local_player.find_in(snapshot);
    if (!player) {
        return false;
    }
    const Zone* zone = map.find_zone(player->zone_id);
    return zone != nullptr && zone->type() == ZoneType::FARM &&
           crop_renderer.is_ready_crop_at(snapshot.modified_tiles, point);
}

VictoryScreen& GameRenderer::victory() { return victory_screen; }

DayEndScreen& GameRenderer::day_end() { return day_end_screen; }


void GameRenderer::draw_player_names(const WorldSnapshot& snapshot, uint16_t zone_id) {
    for (const PlayerSnapshot& player: snapshot.players) {
        if (player.zone_id != zone_id) {
            continue;
        }
        name_tags.draw(player.name, camera.world_to_screen(player.pos_x, player.pos_y),
                       local_player.is(player.player_id));
    }
}


WorldMapPanel& GameRenderer::world_map() { return world_map_panel; }

ChestPanel& GameRenderer::chest() { return chest_panel; }

bool GameRenderer::is_chest_at(const WorldSnapshot& snapshot, const WorldPoint& point) const {
    const std::optional<PlayerSnapshot> player = local_player.find_in(snapshot);
    if (!player) {
        return false;
    }
    // colocados por un jugador (snapshot) o abandonados en la mazmorra (mapa)
    return object_renderer.is_chest_at(snapshot.objects, player->zone_id, point) ||
           map_renderer.is_chest_at(player->zone_id, point.x, point.y);
}
