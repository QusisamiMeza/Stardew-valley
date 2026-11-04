#include "game_renderer.h"

#include <algorithm>
#include <vector>

namespace {
void draw(SDL2pp::Renderer& renderer, const Drawable& d) {
    for (const Layer& layer: d.layers) {
        renderer.Copy(*layer.texture, layer.src, d.dst, 0.0, SDL2pp::NullOpt, d.flip);
    }
}
}  // namespace

GameRenderer::GameRenderer(SDL2pp::Renderer& renderer, const Map& map, uint32_t local_player_id):
        renderer(renderer),
        textures(renderer),
        player_sprite(textures),
        sprites(textures),
        map_renderer(renderer, map, sprites),
        local_player_id(local_player_id),
        map(map) {}

std::optional<PlayerSnapshot> GameRenderer::local_player(const WorldSnapshot& snapshot) const {
    const auto it = std::find_if(
            snapshot.players.begin(), snapshot.players.end(),
            [this](const PlayerSnapshot& player) { return player.player_id == local_player_id; });
    if (it == snapshot.players.end()) {
        return std::nullopt;
    }
    return *it;
}

void GameRenderer::render(const WorldSnapshot& snapshot) {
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
    for (const PlayerSnapshot& player: snapshot.players) {
        if (player.zone_id != zone_id) {
            continue;
        }
        drawables.push_back(player_sprite.make_drawable(camera, player));
    }

    map_renderer.collect_objects(zone_id, camera, drawables);

    std::stable_sort(drawables.begin(), drawables.end(), [](const Drawable& a, const Drawable& b) {
        if (a.on_ground != b.on_ground) {
            return a.on_ground;
        }
        return a.sort_y < b.sort_y;
    });
    for (const Drawable& d: drawables) {
        draw(renderer, d);
    }

    renderer.Present();
}
