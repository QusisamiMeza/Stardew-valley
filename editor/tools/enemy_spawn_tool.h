#ifndef ENEMY_SPAWN_TOOL_H
#define ENEMY_SPAWN_TOOL_H

#include <utility>

#include "tools/paint_tool.h"

class EnemySpawnPlacer;

class EnemySpawnTool: public PaintTool {
public:
    explicit EnemySpawnTool(EnemySpawnPlacer& placer);

    void press(int row, int col, Qt::MouseButton button) override;
    void move(int row, int col, Qt::MouseButtons buttons) override;
    void release(Qt::MouseButton button) override;

private:
    EnemySpawnPlacer& placer;
};

#endif  // ENEMY_SPAWN_TOOL_H
