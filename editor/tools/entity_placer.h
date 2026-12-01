#ifndef ENTITY_PLACER_H
#define ENTITY_PLACER_H

#include <string>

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

    void place_on_free_cell(int row, int col);
    void place_dungeon_portal(int row, int col);
    void place_trap(int row, int col);
    void place_spikes(int row, int col);
    void place_flamethrower(int row, int col, const std::string& label);
    bool is_occupied(int row, int col) const;
    void add_selected_entity(int row, int col);
};

#endif  // ENTITY_PLACER_H
