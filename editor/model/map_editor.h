#ifndef MAP_EDITOR_H
#define MAP_EDITOR_H

#include <QObject>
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

class MapEditor: public QObject {
    Q_OBJECT

public:
    struct SelectedAsset {
        QString id;
        QPixmap pixmap;
        AssetInfo info;
    };

    MapEditor();

    const Map& map() const;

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


    void place_tile(int row, int col, const Tile& tile);
    void erase_object(int anchor_row, int anchor_col);
    void erase_decoration(int anchor_row, int anchor_col);
    void erase_wall(int row, int col);
    void erase_ground(int row, int col);

    void add_entity(const EntitySpawn& entity);
    void remove_entity(int row, int col);
    void remove_portal(int row, int col);
    void add_enemy_spawn(int row, int col);
    void remove_enemy_spawn(int row, int col);
    void add_portal(uint16_t origin_zone, int origin_row, int origin_col, int row, int col);
    void place_dungeon_portal(int row, int col, const std::string& label,
                              const std::string& asset_path);

    // Devuelve los errores del mapa por los que el juego no podría cargar el mismo.
    std::vector<std::string> validation_errors() const;


    bool is_walkable(int row, int col) const;
    bool is_object_base(int row, int col) const;
    bool has_portal(int row, int col) const;
    bool has_wall(int row, int col) const;
    bool has_enemy_spawn(int row, int col) const;
    // Devuelve la Entidad de la celda, sin contar portales ni el spawn del jugador. Si no hay,
    // devuelve nullptr.
    const EntitySpawn* entity_at(int row, int col) const;
    // En los niveles 1 a 10 los portales solo se crean con los assets next y exit
    bool can_create_portals() const;
    // La zona actual es un nivel de la mazmorra (1 a 10): solo ahí van los spawns de enemigos
    bool can_place_enemy_spawns() const;
    // Las trampas también van solo en los niveles 1 a 10
    bool can_place_traps() const;

signals:
    // Señales que avisan a la escena que algo cambió y debe actualizarse.
    void zone_changed();
    void tile_changed(int row, int col, TileLayer layer);
    void entity_changed(int row, int col);
    void portal_changed(int row, int col);

private:
    Map edited_map;
    DungeonEditor dungeon;
    uint16_t zone_id = 0;
    std::optional<SelectedAsset> asset;

    // Zona actual para modificarla desde los comandos
    Zone& edited_zone();
    void clear_overlapped(int row, int col, const Tile& tile);
    // Quita la trampa de ese tipo de la celda; si no hay, no hace nada
    void remove_trap(int row, int col, const std::string& label);
    bool is_dungeon_level() const;
    QString map_name_from_file(const QString& path) const;
};

#endif  // MAP_EDITOR_H
