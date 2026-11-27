#ifndef WORLD_IMAGE_EXPORTER_H
#define WORLD_IMAGE_EXPORTER_H

#include <QPixmap>
#include <QString>
#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

#include "utils/cell_items.h"

class AssetsSet;
class Map;
class MapEditor;
class QPainter;
class Zone;

class WorldImageExporter {
public:
    WorldImageExporter(const MapEditor& editor, const AssetsSet& assets);

    // Lanza MapWriteError si no se puede crear la carpeta o escribir el .toml. Si el mapa no
    // tiene granja o pueblo, no exporta nada.
    void export_world(const QString& map_path) const;

private:
    using PlacedZones = std::vector<std::pair<const Zone*, GridCell>>;

    const MapEditor& editor;
    const AssetsSet& assets;

    void save_image(const QString& image_path, const PlacedZones& zones) const;
    void save_zone_image(const QString& image_path, const Zone& zone) const;
    void draw_zone(QPainter& painter, const Zone& zone, GridCell origin) const;
    void save_toml(const QString& toml_path, const QString& image_name,
                   const PlacedZones& zones) const;

    const Zone* find_town(const Map& map) const;
    std::optional<GridCell> find_portal(const Zone& from, uint16_t to_id) const;
    GridCell town_origin(const Zone& farm, const Zone& town) const;
    bool is_interior(const Zone& zone) const;
    QPixmap most_used_ground(const Zone& zone) const;
};

#endif  // WORLD_IMAGE_EXPORTER_H
