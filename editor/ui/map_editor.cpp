#include "ui/map_editor.h"

#include <QAbstractButton>
#include <QButtonGroup>
#include <QCloseEvent>
#include <QComboBox>
#include <QDockWidget>
#include <QFileDialog>
#include <QFileInfo>
#include <QGraphicsView>
#include <QHBoxLayout>
#include <QImage>
#include <QInputDialog>
#include <QLabel>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QRegularExpression>
#include <QSpinBox>
#include <QToolBar>
#include <QToolButton>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>

#include "map/map_parser.h"
#include "map/map_validator.h"
#include "map/map_writer.h"
#include "tools/brush_tool.h"
#include "tools/bucket_tool.h"
#include "tools/entity_tool.h"
#include "tools/eraser_tool.h"
#include "tools/portal_tool.h"
#include "ui/assets_set.h"
#include "ui/map_scene.h"

const uint16_t MAX_MAP_SIZE = 128;
const uint8_t MAP_TILE_SIZE = 24;
const uint16_t MAP_HEIGHT = 16;
const uint16_t MAP_WIDTH = 16;

const uint16_t DEFAULT_GROUND_INDEX = 0;
const uint8_t ZONE_IMAGE_TILE_SIZE = 16;
const uint8_t MAX_FULL_COLLISION_HEIGHT = 5;

const QString MAPS_DIR = QString(ASSETS_DIR) + "/maps";
const QString MAP_FILE_FILTER = "Mapas (*.toml)";

MapEditor::MapEditor(const QString& map_path, QWidget* parent):
        QMainWindow(parent), map("Nuevo mapa"), dungeon_editor(map) {
    setWindowTitle("Editor de Mapas");
    this->setFixedSize(1680, 920);

    load_map(map_path);

    const Zone& zone = current_zone();
    map_scene = new MapScene(MAP_TILE_SIZE, zone.height(), zone.width(), this);

    auto* central = new QWidget(this);
    auto* layout = new QVBoxLayout(central);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(create_top_toolbar());

    view = new QGraphicsView(map_scene, central);
    view->setAlignment(Qt::AlignCenter);
    layout->addWidget(view);
    setCentralWidget(central);

    create_assets_set();
    connect_scene_to_tools();

    connect(assetsSet, &AssetsSet::asset_selected, this, &MapEditor::on_asset_selected);

    draw_current_zone();
}

void MapEditor::load_map(const QString& map_path) {
    if (map_path.isEmpty()) {
        create_zones();
        return;
    }

    try {
        map = MapParser().load(map_path.toStdString());
    } catch (const MapParseError& error) {
        QMessageBox::critical(
                this, "Editar mapa",
                QString("No se pudo cargar el mapa:\n%1\n\nSe va a crear un mapa nuevo.")
                        .arg(error.what()));
        create_zones();
    }
}

void MapEditor::create_zones() {
    uint16_t id = 0;
    map.add_zone(Zone(id++, ZoneType::FARM, 0, MAP_WIDTH, MAP_HEIGHT));
    map.add_zone(Zone(id++, ZoneType::HOUSE, 0, MAP_WIDTH, MAP_HEIGHT));
    map.add_zone(Zone(id++, ZoneType::BARN, 0, MAP_WIDTH, MAP_HEIGHT));
    map.add_zone(Zone(id++, ZoneType::TOWN, 0, MAP_WIDTH, MAP_HEIGHT));
    map.add_zone(Zone(id++, ZoneType::COMMUNITY_CENTER, 0, MAP_WIDTH, MAP_HEIGHT));
    dungeon_editor.create_dungeon(id, MAP_WIDTH, MAP_HEIGHT);

    // TODO: BORRAR (punto de spawn harcodeado)
    EntitySpawn spawn;
    spawn.kind = EntityKind::SPAWN_POINT;
    spawn.x = 4.5f;
    spawn.y = 4.5f;
    spawn.label = PLAYER_SPAWN_LABEL;
    map.zones().front().add_entity(spawn);
}

void MapEditor::connect_scene_to_tools() {
    connect(map_scene, &MapScene::cell_pressed, this,
            [this](int row, int col, Qt::MouseButton button) {
                active_tool->press(row, col, button);
            });
    connect(map_scene, &MapScene::cell_moved, this,
            [this](int row, int col, Qt::MouseButtons buttons) {
                active_tool->move(row, col, buttons);
            });
    connect(map_scene, &MapScene::mouse_released, this,
            [this](Qt::MouseButton button) { active_tool->release(button); });
}

QWidget* MapEditor::create_top_toolbar() {
    auto* toolbar = new QToolBar(this);

    width_spin = new QSpinBox(toolbar);
    width_spin->setRange(MAP_WIDTH, MAX_MAP_SIZE);
    width_spin->setValue(current_zone().width());

    height_spin = new QSpinBox(toolbar);
    height_spin->setRange(MAP_HEIGHT, MAX_MAP_SIZE);
    height_spin->setValue(current_zone().height());

    auto* resize_button = new QPushButton("Redimensionar", toolbar);
    connect(resize_button, &QPushButton::clicked, this, &MapEditor::on_resize_clicked);

    auto* save_button = new QPushButton("Guardar Mapa", toolbar);
    connect(save_button, &QPushButton::clicked, this, &MapEditor::on_save_clicked);

    auto* zone_combo = new QComboBox(toolbar);
    for (const Zone& zone: map.zones()) {
        zone_combo->addItem(zone_name(zone), zone.id());
    }
    connect(zone_combo, &QComboBox::currentIndexChanged, this, [this, zone_combo](int index) {
        select_zone(uint16_t(zone_combo->itemData(index).toUInt()));
    });

    tools.push_back(std::make_unique<PortalTool>(*this));
    PaintTool* portal = tools.back().get();

    auto* portal_button = new QPushButton("Crear Portal", toolbar);
    portal_button->setObjectName("portal_button");
    portal_button->setEnabled(dungeon_editor.can_create_portals_in(current_zone()));
    connect(portal_button, &QPushButton::clicked, this, [this, portal]() {
        if (active_tool == portal || !active_tool->deactivate()) {
            return;
        }
        active_tool = portal;
        active_tool->activate();
    });

    // Ocupa el espacio libre para dejar el botón de guardar en la otra punta
    auto* spacer = new QWidget(toolbar);
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);

    toolbar->addWidget(new QLabel("Zona: ", toolbar));
    toolbar->addWidget(zone_combo);
    toolbar->addWidget(portal_button);
    toolbar->addSeparator();
    toolbar->addWidget(new QLabel("Ancho: ", toolbar));
    toolbar->addWidget(width_spin);
    toolbar->addSeparator();
    toolbar->addWidget(new QLabel("Alto: ", toolbar));
    toolbar->addWidget(height_spin);
    toolbar->addSeparator();
    toolbar->addWidget(resize_button);
    toolbar->addWidget(spacer);
    toolbar->addWidget(save_button);
    return toolbar;
}

QWidget* MapEditor::create_mode_toolbar() {
    auto* toolbar = new QWidget(this);
    auto* layout = new QHBoxLayout(toolbar);
    layout->setContentsMargins(0, 0, 0, 0);

    auto* group = new QButtonGroup(toolbar);

    QToolButton* brush = add_tool(layout, group, "Pincel", std::make_unique<BrushTool>(*this));
    add_tool(layout, group, "Balde", std::make_unique<BucketTool>(*map_scene, *this));
    QToolButton* eraser =
            add_tool(layout, group, "Goma", std::make_unique<EraserTool>(*map_scene, *this));

    tools.push_back(std::make_unique<EntityTool>(*this));
    PaintTool* entity_tool = tools.back().get();

    connect(assetsSet, &AssetsSet::asset_selected, this,
            [this, brush, eraser, group, entity_tool](const QString&, const QPixmap&,
                                                      const AssetInfo& info) {
                switch_tool_for_asset(info, brush, eraser, group, entity_tool);
            });

    brush->click();
    return toolbar;
}

void MapEditor::switch_tool_for_asset(const AssetInfo& info, QToolButton* brush,
                                      QToolButton* eraser, QButtonGroup* group,
                                      PaintTool* entity_tool) {
    if (info.entity) {
        if (active_tool != entity_tool && active_tool->deactivate()) {
            active_tool = entity_tool;
            active_tool->activate();
        }
        return;
    }

    if (active_tool == entity_tool) {
        group->checkedButton()->click();
    }
    if (eraser->isChecked()) {
        brush->click();
    }
}

QToolButton* MapEditor::add_tool(QHBoxLayout* layout, QButtonGroup* group, const QString& name,
                                 std::unique_ptr<PaintTool> tool) {
    const int id = int(tools.size());
    tools.push_back(std::move(tool));

    auto* button = new QToolButton(layout->parentWidget());
    button->setText(name);
    button->setCheckable(true);
    button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    group->addButton(button, id);
    layout->addWidget(button);

    connect(button, &QToolButton::clicked, this, [this, group, id]() { select_tool(group, id); });

    return button;
}

void MapEditor::select_tool(QButtonGroup* group, int id) {
    PaintTool* tool = tools[id].get();
    if (tool == active_tool) {
        return;
    }

    if (active_tool && !active_tool->deactivate()) {
        if (QAbstractButton* active_button = group->button(tool_index(active_tool))) {
            active_button->setChecked(true);
        }
        return;
    }
    active_tool = tool;
    active_tool->activate();
}

int MapEditor::tool_index(const PaintTool* tool) const {
    const auto it = std::find_if(tools.begin(), tools.end(),
                                 [tool](const std::unique_ptr<PaintTool>& candidate) {
                                     return candidate.get() == tool;
                                 });
    return int(it - tools.begin());
}

void MapEditor::create_assets_set() {
    assetsSet = new AssetsSet(ASSETS_DIR, MAP_TILE_SIZE, this);
    assetsSet->show_zone_assets(current_zone().type());

    auto* panel = new QWidget(this);
    auto* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(create_mode_toolbar());
    layout->addWidget(new QLabel("Assets", panel));
    layout->addWidget(assetsSet);

    auto* dock = new QDockWidget(this);
    dock->setFeatures(QDockWidget::NoDockWidgetFeatures);
    dock->setTitleBarWidget(new QWidget(dock));
    dock->setMinimumWidth(450);
    dock->setWidget(panel);
    addDockWidget(Qt::RightDockWidgetArea, dock);
}

void MapEditor::on_asset_selected(const QString& id, const QPixmap& pixmap, const AssetInfo& info) {
    selected_asset = SelectedAsset{id, pixmap, info};
}

Zone& MapEditor::current_zone() { return *map.find_zone(current_zone_id); }

const Zone& MapEditor::current_zone() const { return *map.find_zone(current_zone_id); }

void MapEditor::select_zone(uint16_t zone_id) {
    current_zone_id = zone_id;
    const Zone& zone = current_zone();

    width_spin->setValue(zone.width());
    height_spin->setValue(zone.height());

    findChild<QPushButton*>("portal_button")
            ->setEnabled(dungeon_editor.can_create_portals_in(zone));

    assetsSet->show_zone_assets(zone.type());
    if (selected_asset && !belongs_to_zone(selected_asset->id, zone.type())) {
        selected_asset.reset();
    }

    map_scene->clear_tiles();
    map_scene->clear_portals();
    map_scene->clear_entities();
    map_scene->resize(zone.height(), zone.width());
    draw_current_zone();
}

void MapEditor::draw_current_zone() {
    draw_zone(*map_scene, current_zone());
    draw_portals();
    draw_entities();
}

void MapEditor::draw_zone(MapScene& scene, const Zone& zone) const {
    for (uint16_t y = 0; y < zone.height(); ++y) {
        for (uint16_t x = 0; x < zone.width(); ++x) {
            for (TileLayer layer: {TileLayer::BACKGROUND, TileLayer::FOREGROUND}) {
                if (!zone.has_tile_at(x, y, layer)) {
                    continue;
                }
                const Tile& tile = zone.tile_at(x, y, layer);
                const auto asset = assetsSet->find_asset(QString::fromStdString(tile.asset_path));
                if (asset) {
                    scene.set_tile(y, x, layer, asset->pixmap, tile.footprint_w,
                                   tile.footprint_h);
                }
            }
        }
    }
}

// Guarda un PNG por zona junto al mapa: <mapa>_<zona>.png (ej. prueba_mazmorra_1.png).
void MapEditor::save_zone_images(const QString& map_path) const {
    const QFileInfo map_file(map_path);

    for (const Zone& zone: map.zones()) {
        MapScene scene(ZONE_IMAGE_TILE_SIZE, zone.height(), zone.width(), nullptr, false);
        draw_zone(scene, zone);

        QImage image(scene.sceneRect().size().toSize(), QImage::Format_ARGB32);
        image.fill(Qt::transparent);
        QPainter painter(&image);
        scene.render(&painter);
        painter.end();

        const QString suffix = zone_name(zone).toLower().replace(' ', '_');
        const QString image_path =
                map_file.dir().filePath(map_file.completeBaseName() + "_" + suffix + ".png");
        image.save(image_path);
    }
}

void MapEditor::draw_portals() {
    for (const EntitySpawn& entity: current_zone().entities()) {
        if (entity.kind != EntityKind::PORTAL) {
            continue;
        }

        const Zone* target = map.find_zone(entity.target_zone);
        const QString tooltip = QString("→ %1 (%2, %3)")
                                        .arg(target ? zone_name(*target) : "zona inexistente")
                                        .arg(int(std::floor(entity.target_x)))
                                        .arg(int(std::floor(entity.target_y)));
        const int row = int(std::floor(entity.y));
        const int col = int(std::floor(entity.x));
        const auto asset = assetsSet->find_asset(QString::fromStdString(entity.asset_path));
        if (asset) {
            map_scene->set_portal(row, col, asset->pixmap, tooltip);
        } else {
            map_scene->set_portal(row, col, tooltip);
        }
    }
}

void MapEditor::draw_entities() {
    for (const EntitySpawn& entity: current_zone().entities()) {
        if (entity.kind == EntityKind::PORTAL) {
            continue;
        }

        const auto asset = assetsSet->find_asset(QString::fromStdString(entity.asset_path));
        if (asset) {
            map_scene->set_entity(int(std::floor(entity.y)), int(std::floor(entity.x)),
                                  asset->pixmap, QString::fromStdString(entity.label));
        }
    }
}

const EntitySpawn* MapEditor::entity_at(int row, int col) const {
    for (const EntitySpawn& entity: current_zone().entities()) {
        const bool player_spawn =
                entity.kind == EntityKind::SPAWN_POINT && entity.label == PLAYER_SPAWN_LABEL;
        // TODO: revisar
        if (entity.kind != EntityKind::PORTAL && !player_spawn &&
            int(std::floor(entity.x)) == col && int(std::floor(entity.y)) == row) {
            return &entity;
        }
    }
    return nullptr;
}

void MapEditor::place_entity(int row, int col) {
    if (!selected_asset || !selected_asset->info.entity) {
        return;
    }

    if (selected_asset->info.entity->kind == EntityKind::PORTAL) {
        place_dungeon_portal(row, col);
        return;
    }

    EntitySpawn entity;
    entity.kind = selected_asset->info.entity->kind;
    entity.x = col + 0.5f;
    entity.y = row + 0.5f;
    entity.asset_path = selected_asset->id.toStdString();
    entity.label = selected_asset->info.entity->label.toStdString();

    current_zone().add_entity(entity);
    map_scene->set_entity(row, col, selected_asset->pixmap, selected_asset->info.entity->label);
}

void MapEditor::place_dungeon_portal(int row, int col) {
    if ((!is_walkable(row, col) && !is_object_base(row, col)) || has_portal(row, col)) {
        show_warning("Portal", "El portal tiene que ir en una celda transitable o en la base de "
                               "un objeto, sin otro portal.");
        return;
    }

    try {
        dungeon_editor.place_portal(current_zone(), row, col,
                                    selected_asset->info.entity->label.toStdString(),
                                    selected_asset->id.toStdString());
    } catch (const DungeonEditError& error) {
        show_warning("Portal", error.what());
        return;
    }
    
    map_scene->clear_portals();
    draw_portals();
}

void MapEditor::remove_entity(int row, int col) {
    if (has_portal(row, col)) {
        remove_portal(row, col);
        return;
    }

    const EntitySpawn* entity = entity_at(row, col);
    if (!entity) {
        return;
    }

    current_zone().remove_entity_at(entity->kind, uint16_t(col), uint16_t(row));
    map_scene->clear_entity(row, col);
}

void MapEditor::on_resize_clicked() {
    const uint16_t width = uint16_t(width_spin->value());
    const uint16_t height = uint16_t(height_spin->value());
    Zone& old_zone = current_zone();

    if (width == old_zone.width() && height == old_zone.height()) {
        return;
    }

    Zone new_zone(old_zone.id(), old_zone.type(), old_zone.dungeon_level(), width, height);

    for (uint16_t y = 0; y < height && y < old_zone.height(); ++y) {
        for (uint16_t x = 0; x < width && x < old_zone.width(); ++x) {
            new_zone.set_tile(x, y, TileLayer::BACKGROUND,
                              old_zone.tile_index_at(x, y, TileLayer::BACKGROUND));

            if (!old_zone.has_tile_at(x, y, TileLayer::FOREGROUND)) {
                continue;
            }
            // Un objeto multi-tile cuya ancla sigue entrando pero el resto no, se descarta
            const Tile& object = old_zone.tile_at(x, y, TileLayer::FOREGROUND);
            if (x + object.footprint_w > width || y + object.footprint_h > height) {
                map_scene->clear_tile(y, x, TileLayer::FOREGROUND);
                continue;
            }

            new_zone.set_tile(x, y, TileLayer::FOREGROUND,
                              old_zone.tile_index_at(x, y, TileLayer::FOREGROUND));
        }
    }

    for (const EntitySpawn& entity: old_zone.entities()) {
        if (new_zone.contains(entity.x, entity.y)) {
            new_zone.add_entity(entity);
        }
    }

    std::vector<Zone>& zones = map.zones();
    zones.erase(zones.begin() + (&old_zone - zones.data()));
    map.add_zone(new_zone);

    map_scene->resize(height, width);
}

void MapEditor::on_save_clicked() {
    dungeon_editor.set_destination_cells();
    const std::vector<std::string> errors = MapValidator().validate(map);
    if (!errors.empty() && !confirm_invalid_save(errors)) {
        return;
    }

    QString path = QFileDialog::getSaveFileName(this, "Guardar mapa", MAPS_DIR, MAP_FILE_FILTER);
    if (path.isEmpty()) {
        return;
    }

    if (!path.endsWith(".toml")) {
        path += ".toml";
    }
    map.set_name(map_name_from_file(path).toStdString());

    try {
        MapWriter().write(map, path.toStdString());
    } catch (const MapWriteError& error) {
        QMessageBox::critical(this, "Guardar mapa",
                              QString("No se pudo guardar el mapa:\n%1").arg(error.what()));
        return;
    }

    save_zone_images(path);
    QMessageBox::information(this, "Éxito", "¡Mapa guardado correctamente!");
}

// TODO: borrar esto y usar un QMessageBox con detalles, como en el validador de mapas
bool MapEditor::confirm_invalid_save(const std::vector<std::string>& errors) {
    QStringList details;
    for (const std::string& error: errors) {
        details << QString::fromStdString(error);
    }

    QMessageBox box(QMessageBox::Warning, "Mapa inválido",
                    QString("El mapa tiene %1 errores y el juego no lo va a poder cargar.\n"
                            "Si se guarda en la carpeta de mapas del servidor, este no arranca.\n\n"
                            "¿Guardar igual?")
                            .arg(errors.size()),
                    QMessageBox::Yes | QMessageBox::No, this);
    box.setDetailedText(details.join("\n"));
    box.setDefaultButton(QMessageBox::No);
    return box.exec() == QMessageBox::Yes;
}

// TODO: cambiar switch
QString MapEditor::zone_name(const Zone& zone) const {
    switch (zone.type()) {
        case ZoneType::FARM:
            return "Granja";
        case ZoneType::TOWN:
            return "Pueblo";
        case ZoneType::DUNGEON:
            if (zone.dungeon_level() == DUNGEON_ENTRANCE_LEVEL) {
                return "Mazmorra Entrada";
            }
            return QString("Mazmorra lvl %1").arg(zone.dungeon_level());
        case ZoneType::BARN:
            return "Granero";
        case ZoneType::HOUSE:
            return "Casa";
        case ZoneType::COMMUNITY_CENTER:
            return "Centro Comunitario";
    }

    return "Zona";
}

QString MapEditor::map_name_from_file(const QString& path) const {
    QStringList words =
            QFileInfo(path).completeBaseName().split(QRegularExpression("[_-]"), Qt::SkipEmptyParts);
    for (QString& word: words) {
        word[0] = word[0].toUpper();
    }

    return words.join(' ');
}

bool MapEditor::is_selectable_portal_destination(const Zone& zone) const {
    const Zone& origin = current_zone();
    const bool inside_dungeon =
            origin.type() == ZoneType::DUNGEON && zone.type() == ZoneType::DUNGEON;
    return zone.id() != current_zone_id && origin.can_connect_to(zone) && !inside_dungeon;
}

void MapEditor::paint_cell(int row, int col) {
    if (!selected_asset) {
        return;
    }

    const AssetInfo& info = selected_asset->info;
    Tile def;
    def.id = selected_asset->id.toStdString();
    def.layer = info.layer;
    def.is_solid = info.collision != Collision::NONE;
    def.asset_path = def.id;

    if (def.layer == TileLayer::FOREGROUND) {
        const bool cell = info.collision == Collision::CELL;
        def.footprint_w = cell ? 1 : footprint_cells(selected_asset->pixmap.width());
        def.footprint_h = info.collision == Collision::FULL ?
                                  std::min(footprint_cells(selected_asset->pixmap.height()),
                                           MAX_FULL_COLLISION_HEIGHT) :
                                  1;

        row -= def.footprint_h - 1;
        col -= (def.footprint_w - 1) / 2;

        if (!is_object_in_bounds(row, col, def.footprint_w, def.footprint_h)) {
            return;
        }
    }

    const uint16_t index = map.add_tile(def);
    current_zone().set_tile(uint16_t(col), uint16_t(row), def.layer, index);
    map_scene->set_tile(row, col, info.layer, selected_asset->pixmap, def.footprint_w,
                        def.footprint_h);
}

bool MapEditor::is_object_in_bounds(int row, int col, uint8_t footprint_w, uint8_t footprint_h) {
    Zone& zone = current_zone();
    if (row < 0 || col < 0 || col + footprint_w > zone.width() ||
        row + footprint_h > zone.height()) {
        return false;
    }

    for (int y = row; y < row + footprint_h; ++y) {
        for (int x = col; x < col + footprint_w; ++x) {
            uint16_t anchor_x = 0;
            uint16_t anchor_y = 0;
            if (zone.object_covers(uint16_t(x), uint16_t(y), anchor_x, anchor_y) &&
                (anchor_x != col || anchor_y != row)) {
                return false;
            }
        }
    }

    return true;
}

void MapEditor::erase_cell(int row, int col) {
    if (has_portal(row, col)) {
        remove_portal(row, col);
        return;
    }

    if (entity_at(row, col)) {
        remove_entity(row, col);
        return;
    }

    Zone& zone = current_zone();
    const uint16_t x = uint16_t(col);
    const uint16_t y = uint16_t(row);
    uint16_t anchor_x = 0;
    uint16_t anchor_y = 0;

    if (zone.object_covers(x, y, anchor_x, anchor_y)) {
        zone.clear_tile(anchor_x, anchor_y, TileLayer::FOREGROUND);
        map_scene->clear_tile(anchor_y, anchor_x, TileLayer::FOREGROUND);

    } else if (zone.tile_index_at(x, y, TileLayer::BACKGROUND) != DEFAULT_GROUND_INDEX) {
        zone.set_tile(x, y, TileLayer::BACKGROUND, DEFAULT_GROUND_INDEX);
        map_scene->clear_tile(row, col, TileLayer::BACKGROUND);
    }
}

void MapEditor::clear_cell(int row, int col) {
    remove_portal(row, col);
    remove_entity(row, col);

    Zone& zone = current_zone();
    const uint16_t x = uint16_t(col);
    const uint16_t y = uint16_t(row);
    uint16_t anchor_x = 0;
    uint16_t anchor_y = 0;

    if (zone.object_covers(x, y, anchor_x, anchor_y)) {
        zone.clear_tile(anchor_x, anchor_y, TileLayer::FOREGROUND);
        map_scene->clear_tile(anchor_y, anchor_x, TileLayer::FOREGROUND);
    }
    zone.set_tile(x, y, TileLayer::BACKGROUND, DEFAULT_GROUND_INDEX);
    map_scene->clear_tile(row, col, TileLayer::BACKGROUND);
}

uint16_t MapEditor::selected_zone_id() const { return current_zone_id; }

std::optional<uint16_t> MapEditor::ask_destination_zone() {
    QStringList names;
    std::vector<uint16_t> ids;

    for (const Zone& zone: map.zones()) {
        if (!is_selectable_portal_destination(zone)) {
            continue;
        }
        
        names << zone_name(zone);
        ids.push_back(zone.id());
    }

    bool confirm = false;
    const QString chosen = QInputDialog::getItem(
            this, "Zona destino", "Selecciona la zona de destino", names, 0, false, &confirm);
    if (!confirm) {
        return std::nullopt;
    }

    return ids[names.indexOf(chosen)];
}

void MapEditor::show_zone(uint16_t zone_id) {
    auto* combo = findChild<QComboBox*>();
    combo->setCurrentIndex(combo->findData(zone_id));
}

bool MapEditor::is_walkable(int row, int col) const {
    return !current_zone().is_solid_at(uint16_t(col), uint16_t(row));
}

bool MapEditor::is_object_base(int row, int col) const {
    const Zone& zone = current_zone();
    uint16_t anchor_x = 0;
    uint16_t anchor_y = 0;
    if (!zone.object_covers(uint16_t(col), uint16_t(row), anchor_x, anchor_y)) {
        return false;
    }

    const Tile& object = zone.tile_at(anchor_x, anchor_y, TileLayer::FOREGROUND);
    return row == anchor_y + object.footprint_h - 1;
}

bool MapEditor::has_portal(int row, int col) const {
    return current_zone().find_entity_at(EntityKind::PORTAL, uint16_t(col), uint16_t(row)) !=
           nullptr;
}

void MapEditor::add_portal(uint16_t origin_zone, int origin_row, int origin_col, int row, int col) {
    EntitySpawn portal;
    portal.kind = EntityKind::PORTAL;
    portal.x = origin_col + 0.5f;
    portal.y = origin_row + 0.5f;
    portal.target_zone = current_zone_id;
    portal.target_x = col + 0.5f;
    portal.target_y = row + 0.5f;
    map.find_zone(origin_zone)->add_entity(portal);
}

void MapEditor::remove_portal(int row, int col) {
    if (current_zone().remove_entity_at(EntityKind::PORTAL, uint16_t(col), uint16_t(row))) {
        map_scene->clear_portal(row, col);
    }
}

void MapEditor::end_portal_creation() { findChild<QButtonGroup*>()->checkedButton()->click(); }

bool MapEditor::confirm_cancel_portal() {
    const QMessageBox::StandardButton response = QMessageBox::question(
            this, "Creación de Portal en curso", "¿Desea cancelar la creación del portal?",
            QMessageBox::Yes | QMessageBox::No);

    return response == QMessageBox::Yes;
}

void MapEditor::show_message(const QString& title, const QString& text) {
    QMessageBox::information(this, title, text);
}

void MapEditor::show_warning(const QString& title, const QString& text) {
    QMessageBox::warning(this, title, text);
}

void MapEditor::closeEvent(QCloseEvent* event) {
    emit closed();
    QMainWindow::closeEvent(event);
}
