#ifndef ENTITY_PLACER_H
#define ENTITY_PLACER_H

class EditorDialogs;
class MapEditor;

class EntityPlacer {
public:
    EntityPlacer(MapEditor& editor, const EditorDialogs& dialogs);

    void place_entity(int row, int col);
    void remove_entity(int row, int col);
    void clear_cell(int row, int col);

private:
    MapEditor& editor;
    const EditorDialogs& dialogs;

    void place_dungeon_portal(int row, int col);
};

#endif  // ENTITY_PLACER_H
