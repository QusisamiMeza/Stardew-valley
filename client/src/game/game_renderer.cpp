#include "game_renderer.h"

#include <algorithm>

GameRenderer::GameRenderer(SDL2pp::Renderer& renderer, const Map& map, uint32_t local_player_id):
        renderer(renderer),
        player_sprite(renderer),
        map_renderer(renderer, map),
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

    for (const PlayerSnapshot& player: snapshot.players) {
        if (player.zone_id != zone_id) {
            continue;
        }
        player_sprite.draw(renderer, camera, player);
    }

    renderer.Present();
}
