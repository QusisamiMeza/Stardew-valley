#include "tools/enemy_spawn_placer.h"

#include "model/map_editor.h"

EnemySpawnPlacer::EnemySpawnPlacer(MapEditor& editor): editor(editor) {}

void EnemySpawnPlacer::place_enemy_spawn(int row, int col) {
    if (!editor.can_place_enemy_spawns() || !editor.is_walkable(row, col) ||
        editor.has_entity(row, col) || editor.has_portal(row, col)) {
        return;
    }

    editor.add_enemy_spawn(row, col);
}

void EnemySpawnPlacer::remove_enemy_spawn(int row, int col) { editor.remove_enemy_spawn(row, col); }
