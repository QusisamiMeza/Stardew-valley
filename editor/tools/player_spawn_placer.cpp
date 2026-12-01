#include "tools/player_spawn_placer.h"

#include "model/map_editor.h"
#include "ui/editor_dialogs.h"

PlayerSpawnPlacer::PlayerSpawnPlacer(MapEditor& editor, const EditorDialogs& dialogs):
        editor(editor), dialogs(dialogs) {}

void PlayerSpawnPlacer::place_player_spawn(int row, int col) {
    if (!editor.can_place_player_spawn()) {
        return;
    }

    if (!editor.is_walkable(row, col) || editor.has_entity(row, col) ||
        editor.has_portal(row, col)) {
        dialogs.show_warning("Spawn", "El spawn del jugador tiene que ir en una celda transitable, "
                                      "sin otra entidad ni portal.");
        return;
    }

    editor.place_player_spawn(row, col);
}
