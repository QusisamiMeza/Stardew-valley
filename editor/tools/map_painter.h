#ifndef MAP_PAINTER_H
#define MAP_PAINTER_H

#include <cstdint>
#include <optional>

#include "ui/map_scene.h"

class EntityPlacer;
class MapEditor;

class MapPainter {
public:
    MapPainter(MapEditor& editor, const MapScene& scene, EntityPlacer& entities);

    void paint_cell(int row, int col);
    void erase_cell(int row, int col);
    void clear_cell(int row, int col);

private:
    MapEditor& editor;
    // Solo para saber qué objeto se ve en una celda (borrar desde la copa)
    const MapScene& scene;
    EntityPlacer& entities;

    bool is_object_in_bounds(int row, int col, uint8_t footprint_w, uint8_t footprint_h) const;
    bool overlaps_other_object(int row, int col, uint8_t footprint_w, uint8_t footprint_h) const;
    // Ancla del objeto que ocupa la celda con su huella o, si no hay, que la cubre con su sprite
    std::optional<GridCell> find_object_at(int row, int col) const;
    // Ancla de la decoración que ocupa la celda con su huella
    std::optional<GridCell> find_decoration_at(int row, int col) const;
};

#endif  // MAP_PAINTER_H
