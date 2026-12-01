#include "tools/player_spawn_tool.h"

#include <utility>

#include "tools/player_spawn_placer.h"

PlayerSpawnTool::PlayerSpawnTool(PlayerSpawnPlacer& placer): placer(placer) {}

void PlayerSpawnTool::press(int row, int col, Qt::MouseButton button) {
    if (button == Qt::LeftButton) {
        placer.place_player_spawn(row, col);
    }
}

void PlayerSpawnTool::move(int, int, Qt::MouseButtons) {}

void PlayerSpawnTool::release(Qt::MouseButton) {}
