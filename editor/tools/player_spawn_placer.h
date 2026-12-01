#ifndef PLAYER_SPAWN_PLACER_H
#define PLAYER_SPAWN_PLACER_H

class EditorDialogs;
class MapEditor;

// Reglas para colocar el punto de aparición del jugador: solo en la granja, en una celda
// transitable y libre. Hay uno solo por granja, así que colocarlo de nuevo lo mueve.
class PlayerSpawnPlacer {
public:
    PlayerSpawnPlacer(MapEditor& editor, const EditorDialogs& dialogs);

    void place_player_spawn(int row, int col);

private:
    MapEditor& editor;
    const EditorDialogs& dialogs;
};

#endif  // PLAYER_SPAWN_PLACER_H
