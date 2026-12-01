#ifndef ZONE_VIEW_H
#define ZONE_VIEW_H

#include "map/zone.h"

class AssetsSet;
class MapEditor;
class MapScene;

class ZoneView {
public:
    ZoneView(MapScene& scene, const AssetsSet& assets, const MapEditor& editor);

    void show_current_zone();
    void draw_tiles(const Zone& zone);
    void update_tile(int row, int col, TileLayer layer);
    void update_entity(int row, int col);
    void update_portal(int row, int col);

private:
    MapScene& scene;
    const AssetsSet& assets;
    const MapEditor& editor;

    void update_cell(const Zone& zone, int row, int col, TileLayer layer);
    void draw_portals(const Zone& zone);
    void draw_portal(const EntitySpawn& portal);
    void draw_entities(const Zone& zone);
    void draw_entity(const EntitySpawn& entity);
    bool is_enemy_spawn(const EntitySpawn& entity) const;
    bool is_player_spawn(const EntitySpawn& entity) const;
    bool is_at(const EntitySpawn& entity, int row, int col) const;
    void draw_flame(const EntitySpawn& trap);
};

#endif  // ZONE_VIEW_H
