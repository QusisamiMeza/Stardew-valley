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
    // Deja la celda de la zona actual igual que en el modelo: dibuja el tile o lo borra
    void update_tile(int row, int col, TileLayer layer);
    // Deja la entidad de la celda igual que en la zona actual: la dibuja o la borra
    void update_entity(int row, int col);
    // Lo mismo con el portal de la celda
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
    // La entidad (o portal) está en la celda
    bool is_at(const EntitySpawn& entity, int row, int col) const;
};

#endif  // ZONE_VIEW_H
