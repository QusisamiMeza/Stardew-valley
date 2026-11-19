#ifndef ENEMY_SPAWN_PLACER_H
#define ENEMY_SPAWN_PLACER_H

class MapEditor;

class EnemySpawnPlacer {
public:
    explicit EnemySpawnPlacer(MapEditor& editor);

    void place_enemy_spawn(int row, int col);
    void remove_enemy_spawn(int row, int col);

private:
    MapEditor& editor;
};

#endif  // ENEMY_SPAWN_PLACER_H
