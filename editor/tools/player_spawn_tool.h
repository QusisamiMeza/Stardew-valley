#ifndef PLAYER_SPAWN_TOOL_H
#define PLAYER_SPAWN_TOOL_H

#include <utility>

#include "tools/paint_tool.h"

class PlayerSpawnPlacer;

// Clic izquierdo coloca (o mueve) el spawn del jugador. No se borra: la granja siempre tiene uno.
class PlayerSpawnTool: public PaintTool {
public:
    explicit PlayerSpawnTool(PlayerSpawnPlacer& placer);

    void press(int row, int col, Qt::MouseButton button) override;
    void move(int row, int col, Qt::MouseButtons buttons) override;
    void release(Qt::MouseButton button) override;

private:
    PlayerSpawnPlacer& placer;
};

#endif  // PLAYER_SPAWN_TOOL_H
