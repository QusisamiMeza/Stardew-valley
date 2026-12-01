#include "ui/world_image_exporter.h"

#include <QDir>
#include <QFileInfo>
#include <QImage>
#include <QPainter>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <map>
#include <optional>
#include <set>
#include <utility>
#include <vector>

#include <toml++/toml.hpp>

#include "map/map_writer.h"
#include "model/map_editor.h"
#include "ui/assets_set.h"
#include "ui/map_scene.h"
#include "ui/zone_view.h"
#include "utils/cell_items.h"

const int WORLD_TILE_SIZE = 16;
const QString WORLD_FILE_SUFFIX = "_mundo";
const QString UTILS_DIR_SUFFIX = "_utils";

WorldImageExporter::WorldImageExporter(const MapEditor& editor, const AssetsSet& assets):
        editor(editor), assets(assets) {}

const Zone* WorldImageExporter::find_town(const Map& map) const {
    for (const Zone& zone: map.zones()) {
        // cppcheck-suppress useStlAlgorithm
        if (zone.type() == ZoneType::TOWN) {
            return &zone;
        }
    }

    return nullptr;
}

std::optional<GridCell> WorldImageExporter::find_portal(const Zone& from, uint16_t to_id) const {
    for (const EntitySpawn& entity: from.entities()) {
        // cppcheck-suppress useStlAlgorithm
        if (entity.kind == EntityKind::PORTAL && entity.target_zone == to_id) {
            return GridCell{int(std::floor(entity.y)), int(std::floor(entity.x))};
        }
    }

    return std::nullopt;
}

GridCell WorldImageExporter::town_origin(const Zone& farm, const Zone& town) const {
    const std::optional<GridCell> farm_portal = find_portal(farm, town.id());
    const std::optional<GridCell> town_portal = find_portal(town, farm.id());
    if (!farm_portal || !town_portal) {
        return GridCell{farm.height(), 0};
    }

    const int bottom = farm.height() - 1 - farm_portal->row;
    const int top = farm_portal->row;
    const int right = farm.width() - 1 - farm_portal->col;
    const int left = farm_portal->col;
    const int nearest = std::min({bottom, top, right, left});
    const int align_row = farm_portal->row - town_portal->row;
    const int align_col = farm_portal->col - town_portal->col;

    if (nearest == bottom) {
        return GridCell{farm.height(), align_col};
    }
    if (nearest == top) {
        return GridCell{-town.height(), align_col};
    }
    if (nearest == right) {
        return GridCell{align_row, farm.width()};
    }

    return GridCell{align_row, -town.width()};
}

bool WorldImageExporter::is_interior(const Zone& zone) const {
    return zone.type() == ZoneType::HOUSE || zone.type() == ZoneType::BARN ||
           zone.type() == ZoneType::COMMUNITY_CENTER ||
           (zone.type() == ZoneType::DUNGEON && zone.dungeon_level() == DUNGEON_ENTRANCE_LEVEL);
}

void WorldImageExporter::export_world(const QString& map_path) const {
    const Map& map = editor.map();
    const Zone* farm = map.farm_zone();
    const Zone* town = find_town(map);
    if (farm == nullptr || town == nullptr) {
        return;
    }

    // Se corre todo para que ninguna zona quede en coordenadas negativas
    const GridCell town_cell = town_origin(*farm, *town);
    const GridCell shift{-std::min(0, town_cell.row), -std::min(0, town_cell.col)};
    const PlacedZones zones = {
            {farm, shift}, {town, GridCell{town_cell.row + shift.row, town_cell.col + shift.col}}};

    // Todo va en <mapa>_utils, al lado del mapa: así el servidor no confunde el .toml con un mapa
    const QFileInfo map_file(map_path);
    const QDir utils_dir(map_file.dir().filePath(map_file.completeBaseName() + UTILS_DIR_SUFFIX));
    if (!utils_dir.mkpath(".")) {
        throw MapWriteError("no se pudo crear la carpeta " + utils_dir.path().toStdString());
    }

    const QString base_name = map_file.completeBaseName() + WORLD_FILE_SUFFIX;
    const QString image_name = base_name + ".png";

    save_toml(utils_dir.filePath(base_name + ".toml"), image_name, zones);
    save_image(utils_dir.filePath(image_name), zones);

    for (const auto& [zone, origin]: zones) {
        save_zone_image(utils_dir.filePath(map_file.completeBaseName() + "_" +
                                           zone_type_name(zone->type()) + ".png"),
                        *zone);
    }
}

void WorldImageExporter::save_image(const QString& image_path, const PlacedZones& zones) const {
    int width = 0;
    int height = 0;
    for (const auto& [zone, origin]: zones) {
        width = std::max(width, origin.col + zone->width());
        height = std::max(height, origin.row + zone->height());
    }
    QImage image(width * WORLD_TILE_SIZE, height * WORLD_TILE_SIZE, QImage::Format_ARGB32);
    image.fill(Qt::transparent);
    QPainter painter(&image);

    const QPixmap ground = most_used_ground(*editor.map().farm_zone());
    if (!ground.isNull()) {
        painter.drawTiledPixmap(image.rect(), ground.scaled(WORLD_TILE_SIZE, WORLD_TILE_SIZE));
    }

    for (const auto& [zone, origin]: zones) {
        draw_zone(painter, *zone, origin);
    }

    painter.end();
    image.save(image_path);
}

void WorldImageExporter::save_zone_image(const QString& image_path, const Zone& zone) const {
    QImage image(zone.width() * WORLD_TILE_SIZE, zone.height() * WORLD_TILE_SIZE,
                 QImage::Format_ARGB32);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    draw_zone(painter, zone, GridCell{0, 0});
    painter.end();
    image.save(image_path);
}

void WorldImageExporter::draw_zone(QPainter& painter, const Zone& zone, GridCell origin) const {
    MapScene scene(WORLD_TILE_SIZE, zone.height(), zone.width(), nullptr, false);
    ZoneView(scene, assets, editor).draw_tiles(zone);
    const QRectF target(origin.col * WORLD_TILE_SIZE, origin.row * WORLD_TILE_SIZE,
                        scene.sceneRect().width(), scene.sceneRect().height());

    scene.render(&painter, target, scene.sceneRect());
}

QPixmap WorldImageExporter::most_used_ground(const Zone& zone) const {
    std::map<uint16_t, int> cells_by_tile;
    for (uint16_t y = 0; y < zone.height(); ++y) {
        for (uint16_t x = 0; x < zone.width(); ++x) {
            ++cells_by_tile[zone.tile_index_at(x, y, TileLayer::BACKGROUND)];
        }
    }

    const auto most_used =
            std::max_element(cells_by_tile.begin(), cells_by_tile.end(),
                             [](const auto& a, const auto& b) { return a.second < b.second; });
    const Tile& tile = zone.palette()[most_used->first];
    const auto asset = assets.find_asset(QString::fromStdString(tile.asset_path));

    return asset ? asset->pixmap : QPixmap();
}

void WorldImageExporter::save_toml(const QString& toml_path, const QString& image_name,
                                   const PlacedZones& zones) const {
    const Map& map = editor.map();
    toml::array zone_entries;
    toml::array portal_entries;
    std::set<uint16_t> exported_portals;

    for (const auto& [zone, origin]: zones) {
        zone_entries.push_back(toml::table{{"zone", zone_type_name(zone->type())},
                                           {"offset_x", origin.col * WORLD_TILE_SIZE},
                                           {"offset_y", origin.row * WORLD_TILE_SIZE}});

        for (const EntitySpawn& entity: zone->entities()) {
            const Zone* target_zone = map.find_zone(entity.target_zone);
            if (entity.kind != EntityKind::PORTAL || target_zone == nullptr ||
                !is_interior(*target_zone) || !exported_portals.insert(target_zone->id()).second) {
                continue;
            }

            const int col = origin.col + int(std::floor(entity.x));
            const int row = origin.row + int(std::floor(entity.y));
            portal_entries.push_back(
                    toml::table{{"zone", zone_type_name(target_zone->type())},
                                {"x", col * WORLD_TILE_SIZE + WORLD_TILE_SIZE / 2},
                                {"y", row * WORLD_TILE_SIZE + WORLD_TILE_SIZE / 2}});
        }
    }

    std::ofstream out(toml_path.toStdString());
    if (!out) {
        throw MapWriteError("no se pudo escribir el mapa general");
    }
    out << toml::table{{"image", image_name.toStdString()},
                       {"tile_size", WORLD_TILE_SIZE},
                       {"zones", zone_entries},
                       {"portals", portal_entries}}
        << "\n";
}
