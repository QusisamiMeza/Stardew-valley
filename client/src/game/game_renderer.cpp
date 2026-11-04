#include "game_renderer.h"

#include <algorithm>

GameRenderer::GameRenderer(SDL2pp::Renderer& renderer, const Map& map, uint32_t local_player_id):
        renderer(renderer),
        player_sprite(renderer),
        map_renderer(renderer, map),
        local_player_id(local_player_id) {}

uint16_t GameRenderer::local_zone(const WorldSnapshot& snapshot) const {
    const auto local_player = std::find_if(
            snapshot.players.begin(), snapshot.players.end(),
            [this](const PlayerSnapshot& player) { return player.player_id == local_player_id; });

    if (local_player == snapshot.players.end()) {
        return 0;
    }
    return local_player->zone_id;
}

void GameRenderer::render(const WorldSnapshot& snapshot) {
    renderer.SetDrawColor(0, 0, 0, 255);  // negro provisional
    renderer.Clear();

    const uint16_t zone_id = local_zone(snapshot);
    map_renderer.draw_background(zone_id);

    for (const PlayerSnapshot& player: snapshot.players) {
        if (player.zone_id != zone_id) {
            continue;
        }
        player_sprite.draw(renderer, player);
    }

    renderer.Present();
}
