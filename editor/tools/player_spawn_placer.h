#ifndef PLAYER_SPAWN_PLACER_H
#define PLAYER_SPAWN_PLACER_H

class EditorDialogs;
class MapEditor;

class PlayerSpawnPlacer {
public:
    PlayerSpawnPlacer(MapEditor& editor, const EditorDialogs& dialogs);

    void place_player_spawn(int row, int col);

private:
    MapEditor& editor;
    const EditorDialogs& dialogs;
};

#endif  // PLAYER_SPAWN_PLACER_H
