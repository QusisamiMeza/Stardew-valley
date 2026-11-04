#include "ui/map_editor.h"

#include "ui/map_scene.h"
#include "ui/assets_set.h"
#include "tools/brush_tool.h"
#include "tools/bucket_tool.h"
#include "tools/eraser_tool.h"
#include "map/map_validator.h"
#include "map/map_writer.h"

#include <algorithm>

#include <QButtonGroup>
#include <QCloseEvent>
#include <QComboBox>
#include <QDockWidget>
#include <QFileDialog>
#include <QGraphicsView>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QToolBar>
#include <QToolButton>
#include <QVBoxLayout>

#define MAX_MAP_SIZE 255
#define MAP_TILE_SIZE 24
#define MAP_HEIGHT 48
#define MAP_WIDTH 48

#define DEFAULT_GROUND_INDEX 0
#define DUNGEON_LEVELS 10

static const QString MAPS_DIR = QString(ASSETS_DIR) + "/maps";
static const QString MAP_FILE_FILTER = "Mapas (*.toml)";

static TileLayer to_tile_layer(LayerType layer) {
    return layer == LayerType::BACKGROUND ? TileLayer::BACKGROUND : TileLayer::FOREGROUND;
}

static LayerType to_layer_type(TileLayer layer) {
    return layer == TileLayer::BACKGROUND ? LayerType::BACKGROUND : LayerType::FOREGROUND;
}

static QString zone_name(const Zone &zone) {
    switch (zone.type()) {
        case ZoneType::FARM:    return "Granja";
        case ZoneType::TOWN:    return "Pueblo";
        case ZoneType::DUNGEON: return QString("Mazmorra %1").arg(zone.dungeon_level());
    }
    return "Zona";
}

static uint8_t footprint_of(int pixels) {
    const int cells = (pixels + SOURCE_TILE_SIZE - 1) / SOURCE_TILE_SIZE;
    return uint8_t(std::clamp(cells, 1, int(MAX_FOOTPRINT)));
}

MapEditor::MapEditor(QWidget *parent): QMainWindow(parent), map("Nuevo mapa") {
    setWindowTitle("Editor de Mapas");
    this->setFixedSize(1680, 920);

    create_zones();

    map_scene = new MapScene(MAP_TILE_SIZE, MAP_HEIGHT, MAP_WIDTH, this);

    auto *central = new QWidget(this);
    auto *layout = new QVBoxLayout(central);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(create_top_toolbar());

    view = new QGraphicsView(map_scene, central);
    view->setAlignment(Qt::AlignCenter);
    layout->addWidget(view);
    setCentralWidget(central);

    create_assets_set();
    connect_scene_to_tools();

    connect(assetsSet, &AssetsSet::asset_selected, this, &MapEditor::on_asset_selected);
}

void MapEditor::create_zones() {
    uint16_t id = 0;
    map.add_zone(Zone(id++, ZoneType::FARM, 0, MAP_WIDTH, MAP_HEIGHT));
    map.add_zone(Zone(id++, ZoneType::TOWN, 0, MAP_WIDTH, MAP_HEIGHT));
    for (uint8_t level = 1; level <= DUNGEON_LEVELS; ++level) {
        map.add_zone(Zone(id++, ZoneType::DUNGEON, level, MAP_WIDTH, MAP_HEIGHT));
    }
}

void MapEditor::connect_scene_to_tools() {
    connect(map_scene, &MapScene::cell_pressed, this,
            [this](int row, int col, Qt::MouseButton button) { active_tool->press(row, col, button); });
    connect(map_scene, &MapScene::cell_moved, this,
            [this](int row, int col, Qt::MouseButtons buttons) { active_tool->move(row, col, buttons); });
    connect(map_scene, &MapScene::mouse_released, this,
            [this](Qt::MouseButton button) { active_tool->release(button); });
}

QWidget *MapEditor::create_top_toolbar() {
    auto *toolbar = new QToolBar(this);

    width_spin = new QSpinBox(toolbar);
    width_spin->setRange(MAP_WIDTH, MAX_MAP_SIZE);
    width_spin->setValue(current_zone().width());

    height_spin = new QSpinBox(toolbar);
    height_spin->setRange(MAP_HEIGHT, MAX_MAP_SIZE);
    height_spin->setValue(current_zone().height());

    auto *resize_button = new QPushButton("Redimensionar", toolbar);
    connect(resize_button, &QPushButton::clicked, this, &MapEditor::on_resize_clicked);

    auto *save_button = new QPushButton("Guardar Mapa", toolbar);
    connect(save_button, &QPushButton::clicked, this, &MapEditor::on_save_clicked);

    auto *zone_combo = new QComboBox(toolbar);
    for (const Zone &zone : map.zones()) {
        zone_combo->addItem(zone_name(zone), zone.id());
    }
    connect(zone_combo, &QComboBox::currentIndexChanged, this, [this, zone_combo](int index) {
        select_zone(uint16_t(zone_combo->itemData(index).toUInt()));
    });

    toolbar->addWidget(save_button);
    toolbar->addWidget(zone_combo);
    toolbar->addSeparator();
    toolbar->addWidget(new QLabel("Ancho: ", toolbar));
    toolbar->addWidget(width_spin);
    toolbar->addSeparator();
    toolbar->addWidget(new QLabel("Alto: ", toolbar));
    toolbar->addWidget(height_spin);
    toolbar->addSeparator();
    toolbar->addWidget(resize_button);
    return toolbar;
}

QWidget *MapEditor::create_mode_toolbar() {
    auto *toolbar = new QWidget(this);
    auto *layout = new QHBoxLayout(toolbar);
    layout->setContentsMargins(0, 0, 0, 0);

    auto *group = new QButtonGroup(toolbar);

    QToolButton *brush = add_tool(layout, group, "Pincel", std::make_unique<BrushTool>(*this));
    add_tool(layout, group, "Balde", std::make_unique<BucketTool>(*map_scene, *this));
    QToolButton *eraser = add_tool(layout, group, "Goma", std::make_unique<EraserTool>(*map_scene, *this));

    // Elegir un asset con la goma activa pasa al pincel
    connect(assetsSet, &AssetsSet::asset_selected, this, [brush, eraser]() {
        if (eraser->isChecked()) {
            brush->click();
        }
    });

    brush->click();
    return toolbar;
}

QToolButton *MapEditor::add_tool(QHBoxLayout *layout, QButtonGroup *group, const QString &name,
                                 std::unique_ptr<PaintTool> tool) {
    PaintTool *tool_ptr = tool.get();
    tools.push_back(std::move(tool));

    auto *button = new QToolButton(layout->parentWidget());
    button->setText(name);
    button->setCheckable(true);
    button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    group->addButton(button);
    layout->addWidget(button);

    connect(button, &QToolButton::clicked, this, [this, tool_ptr]() {
        active_tool = tool_ptr;
    });
    
    return button;
}

void MapEditor::create_assets_set() {
    assetsSet = new AssetsSet(ASSETS_DIR, MAP_TILE_SIZE, this);

    auto *panel = new QWidget(this);
    auto *layout = new QVBoxLayout(panel);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(create_mode_toolbar());
    layout->addWidget(new QLabel("Assets", panel));
    layout->addWidget(assetsSet);

    auto *dock = new QDockWidget(this);
    dock->setFeatures(QDockWidget::NoDockWidgetFeatures);
    dock->setTitleBarWidget(new QWidget(dock));
    dock->setMinimumWidth(400);
    dock->setWidget(panel);
    addDockWidget(Qt::RightDockWidgetArea, dock);
}

void MapEditor::on_asset_selected(const QString &id, const QPixmap &pixmap, const AssetInfo &info) {
    selected_asset = SelectedAsset{id, pixmap, info};
}

Zone &MapEditor::current_zone() {
    return *map.find_zone(current_zone_id);
}

void MapEditor::select_zone(uint16_t zone_id) {
    current_zone_id = zone_id;
    const Zone &zone = current_zone();

    width_spin->setValue(zone.width());
    height_spin->setValue(zone.height());

    map_scene->clear_tiles();
    map_scene->resize(zone.height(), zone.width());
    draw_current_zone();
}

// Dibuja los tiles de la zona actual. El asset_path de cada tile es el id del asset en AssetsSet.
void MapEditor::draw_current_zone() {
    const Zone &zone = current_zone();
    for (uint16_t y = 0; y < zone.height(); ++y) {
        for (uint16_t x = 0; x < zone.width(); ++x) {
            for (TileLayer layer : {TileLayer::BACKGROUND, TileLayer::FOREGROUND}) {
                if (!zone.has_tile_at(x, y, layer)) {
                    continue;
                }
                const Tile &tile = zone.tile_at(x, y, layer);
                const auto asset = assetsSet->find_asset(QString::fromStdString(tile.asset_path));
                if (asset) {
                    map_scene->set_tile(y, x, to_layer_type(layer), asset->pixmap);
                }
            }
        }
    }
}

void MapEditor::on_resize_clicked() {
    const uint16_t width = uint16_t(width_spin->value());
    const uint16_t height = uint16_t(height_spin->value());
    Zone &old_zone = current_zone();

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
            const Tile &object = old_zone.tile_at(x, y, TileLayer::FOREGROUND);
            if (x + object.footprint_w > width || y + object.footprint_h > height) {
                map_scene->clear_tile(y, x, LayerType::FOREGROUND);
                continue;
            }

            new_zone.set_tile(x, y, TileLayer::FOREGROUND,
                              old_zone.tile_index_at(x, y, TileLayer::FOREGROUND));
        }
    }

    for (const EntitySpawn &entity : old_zone.entities()) {
        if (new_zone.contains(entity.x, entity.y)) {
            new_zone.add_entity(entity);
        }
    }

    std::vector<Zone> &zones = map.zones();
    zones.erase(zones.begin() + (&old_zone - zones.data()));
    map.add_zone(new_zone);

    map_scene->resize(uint8_t(height), uint8_t(width));
}

void MapEditor::on_save_clicked() {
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

    try {
        MapWriter().write(map, path.toStdString());
        QMessageBox::information(this, "Éxito", "¡Mapa guardado correctamente!");
    } catch (const MapWriteError &error) {
        QMessageBox::critical(this, "Guardar mapa",
                              QString("No se pudo guardar el mapa:\n%1").arg(error.what()));
    }
}

// TODO: borrar esto y usar un QMessageBox con detalles, como en el validador de mapas
bool MapEditor::confirm_invalid_save(const std::vector<std::string> &errors) {
    QStringList details;
    for (const std::string &error : errors) {
        details << QString::fromStdString(error);
    }

    QMessageBox box(QMessageBox::Warning, "Mapa inválido",
                    QString("El mapa tiene %1 errores y el juego no lo va a poder cargar.\n"
                            "Si se guarda en la carpeta de mapas del servidor, este no arranca.\n\n"
                            "¿Guardar igual?").arg(errors.size()),
                    QMessageBox::Yes | QMessageBox::No, this);
    box.setDetailedText(details.join("\n"));
    box.setDefaultButton(QMessageBox::No);
    return box.exec() == QMessageBox::Yes;
}

void MapEditor::paint_cell(int row, int col) {
    if (!selected_asset) {
        return;
    }

    const AssetInfo &info = selected_asset->info;
    Tile def;
    def.id = selected_asset->id.toStdString();
    def.layer = to_tile_layer(info.layer);
    def.is_solid = info.collidable;
    def.asset_path = def.id;

    if (def.layer == TileLayer::FOREGROUND) {
        def.footprint_w = footprint_of(selected_asset->pixmap.width());
        def.footprint_h = footprint_of(selected_asset->pixmap.height());
        row -= def.footprint_h - 1;
        if (!is_object_in_bounds(row, col, def.footprint_w, def.footprint_h)) {
            return;
        }
    }

    const uint16_t index = map.add_tile(def);
    current_zone().set_tile(uint16_t(col), uint16_t(row), def.layer, index);
    map_scene->set_tile(row, col, info.layer, selected_asset->pixmap);
}

bool MapEditor::is_object_in_bounds(int row, int col, uint8_t footprint_w, uint8_t footprint_h) {
    Zone &zone = current_zone();
    if (row < 0 || col + footprint_w > zone.width() || row + footprint_h > zone.height()) {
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
    Zone &zone = current_zone();
    const uint16_t x = uint16_t(col);
    const uint16_t y = uint16_t(row);
    uint16_t anchor_x = 0;
    uint16_t anchor_y = 0;

    if (zone.object_covers(x, y, anchor_x, anchor_y)) {
        zone.clear_tile(anchor_x, anchor_y, TileLayer::FOREGROUND);
        map_scene->clear_tile(anchor_y, anchor_x, LayerType::FOREGROUND);

    } else if (zone.tile_index_at(x, y, TileLayer::BACKGROUND) != DEFAULT_GROUND_INDEX) {
        zone.set_tile(x, y, TileLayer::BACKGROUND, DEFAULT_GROUND_INDEX);
        map_scene->clear_tile(row, col, LayerType::BACKGROUND);
    }
}

void MapEditor::clear_cell(int row, int col) {
    Zone &zone = current_zone();
    const uint16_t x = uint16_t(col);
    const uint16_t y = uint16_t(row);
    uint16_t anchor_x = 0;
    uint16_t anchor_y = 0;

    if (zone.object_covers(x, y, anchor_x, anchor_y)) {
        zone.clear_tile(anchor_x, anchor_y, TileLayer::FOREGROUND);
        map_scene->clear_tile(anchor_y, anchor_x, LayerType::FOREGROUND);
    }
    zone.set_tile(x, y, TileLayer::BACKGROUND, DEFAULT_GROUND_INDEX);
    map_scene->clear_tile(row, col, LayerType::BACKGROUND);
}

void MapEditor::closeEvent(QCloseEvent *event) {
    emit closed();
    QMainWindow::closeEvent(event);
}
