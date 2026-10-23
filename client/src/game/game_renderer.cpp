#include "game_renderer.h"

GameRenderer::GameRenderer(SDL2pp::Renderer& renderer):
        renderer(renderer), player_sprite(renderer) {}

void GameRenderer::render(const WorldSnapshot& snapshot) {
    renderer.SetDrawColor(0, 0, 0, 255);  // negro provisional
    renderer.Clear();

    for (const PlayerSnapshot& player: snapshot.players) {
        player_sprite.draw(renderer, player);
    }

    renderer.Present();
}
