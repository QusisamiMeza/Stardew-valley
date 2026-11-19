#include "tools/enemy_spawn_tool.h"

#include <utility>

#include "tools/enemy_spawn_placer.h"

EnemySpawnTool::EnemySpawnTool(EnemySpawnPlacer& placer): placer(placer) {}

void EnemySpawnTool::press(int row, int col, Qt::MouseButton button) {
    if (button == Qt::LeftButton) {
        placer.place_enemy_spawn(row, col);
    } else if (button == Qt::RightButton) {
        placer.remove_enemy_spawn(row, col);
    }
}

void EnemySpawnTool::move(int, int, Qt::MouseButtons) {}

void EnemySpawnTool::release(Qt::MouseButton) {}
