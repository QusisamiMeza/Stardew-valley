#ifndef MAP_EDITOR_H
#define MAP_EDITOR_H

#include <QPixmap>
#include <QString>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "map/map.h"
#include "model/assets_info.h"
#include "model/dungeon_editor.h"

const uint16_t NEW_ZONE_WIDTH = 16;
const uint16_t NEW_ZONE_HEIGHT = 16;

class MapEditor {
public:
    struct SelectedAsset {
        QString id;
        QPixmap pixmap;
        AssetInfo info;
    };

    MapEditor();

    Map& map();
    const Map& map() const;
    DungeonEditor& dungeon_editor();

    Zone& current_zone();
    const Zone& current_zone() const;
    uint16_t current_zone_id() const;

    void select_zone(uint16_t zone_id);
    void select_asset(const QString& id, const QPixmap& pixmap, const AssetInfo& info);
    const std::optional<SelectedAsset>& selected_asset() const;

    // Carga el mapa desde path. Lanza MapParseError si no se puede.
    void load(const QString& path);
    // Guarda en path con el nombre sacado del archivo. Lanza MapWriteError si no se puede.
    void save(const QString& path);

    void create_zones();
    void complete_dungeon_portals();
    void resize_current_zone(uint16_t width, uint16_t height);

    // Devuelve los errores del mapa por los que el juego no podría cargar el mismo.
    std::vector<std::string> validation_errors() const;

    
    bool is_walkable(int row, int col) const;
    bool is_object_base(int row, int col) const;
    bool has_portal(int row, int col) const;
    // Devuelve la Entidad de la celda, sin contar portales ni el spawn del jugador. Si no hay, devuelve nullptr.
    const EntitySpawn* entity_at(int row, int col) const;

private:
    Map edited_map;
    DungeonEditor dungeon;
    uint16_t zone_id = 0;
    std::optional<SelectedAsset> asset;

    QString map_name_from_file(const QString& path) const;
};

#endif  // MAP_EDITOR_H
