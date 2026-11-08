#include "ui/assets_set.h"

#include <QDebug>
#include <QDir>
#include <QDirIterator>
#include <QPixmap>
#include <algorithm>
#include <string>

#include <toml++/toml.hpp>

static constexpr int ID_ROLE = Qt::UserRole;
static constexpr int PIXMAP_ROLE = Qt::UserRole + 1;
static constexpr int INFO_ROLE = Qt::UserRole + 2;

static const QString WORLD_DIR = "world";

AssetsSet::AssetsSet(const QString& assets_path, int map_tile_size, QWidget* parent):
        QTabWidget(parent),
        assets_path(assets_path),
        icon_scale(qreal(map_tile_size) / SOURCE_TILE_SIZE) {
    load_collisions();
    load_assets();
}

void AssetsSet::load_collisions() {
    const QString path = QDir(assets_path).filePath("config/collision.toml");
    if (!QFileInfo::exists(path)) {
        return;
    }

    toml::table table;
    try {
        table = toml::parse_file(path.toStdString());
    } catch (const toml::parse_error& error) {
        qWarning() << "No se pudo leer" << path << ":"
                   << QString::fromStdString(std::string(error.description()));
        return;
    }

    const QList<QPair<std::string, Collision>> lists = {
            {"base_collision", Collision::BASE},
            {"full_collision", Collision::FULL},
    };

    for (const auto& [key, collision]: lists) {
        const toml::array* ids = table[key].as_array();
        if (!ids) {
            continue;
        }
        for (const toml::node& id: *ids) {
            if (const auto text = id.value<std::string>()) {
                collision_by_id.insert(QString::fromStdString(*text), collision);
            }
        }
    }
}

void AssetsSet::load_assets() {
    const QDir root(QDir(assets_path).filePath(WORLD_DIR));

    QStringList categories;
    QDirIterator it(root.path(), QDir::Dirs | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString dir = it.next();
        if (!QDir(dir).entryList({"*.png"}, QDir::Files).isEmpty()) {
            categories << root.relativeFilePath(dir);
        }
    }
    categories.sort();

    for (const QString& category: categories) {
        QListWidget* list = create_tab(category);
        const AssetInfo info = get_asset_info(category);

        const QFileInfoList files =
                QDir(root.filePath(category)).entryInfoList({"*.png"}, QDir::Files, QDir::Name);
        for (const QFileInfo& file: files) {
            const QPixmap pixmap(file.filePath());
            if (pixmap.isNull()) {
                continue;
            }

            const QString id = category + "/" + file.fileName();
            if (file.completeBaseName().endsWith("_set")) {
                add_asset_set(list, id, pixmap, info, load_sprites(file, pixmap.size()));
            } else {
                AssetInfo asset_info = info;
                if (asset_info.collision != Collision::NONE && collision_by_id.contains(id)) {
                    asset_info.collision = collision_by_id.value(id);
                }
                if (asset_info.entity && asset_info.entity->kind == EntityKind::NPC) {
                    asset_info.entity->label = npc_label(id);
                }
                add_asset(list, id, pixmap, asset_info);
            }
        }
    }
}

QListWidget* AssetsSet::create_tab(const QString& category) {
    auto* list = new QListWidget(this);
    list->setViewMode(QListView::IconMode);
    list->setIconSize(QSize(0, 0));
    list->setResizeMode(QListView::Adjust);
    list->setMovement(QListView::Static);
    list->setSpacing(4);
    connect(list, &QListWidget::itemClicked, this, &AssetsSet::on_item_clicked);

    QString title = category;
    addTab(list, title.replace("/", " / "));
    return list;
}

void AssetsSet::add_asset(QListWidget* list, const QString& id, const QPixmap& asset,
                          const AssetInfo& info) {
    const QPixmap icon =
            asset.scaled(asset.size() * icon_scale, Qt::IgnoreAspectRatio, Qt::FastTransformation);
    list->setIconSize(list->iconSize().expandedTo(icon.size()));

    auto* item = new QListWidgetItem(QIcon(icon), QString(), list);
    item->setData(ID_ROLE, id);
    item->setData(PIXMAP_ROLE, asset);
    item->setData(INFO_ROLE, QVariant::fromValue(info));

    assets_by_id.insert(id, {asset, info});
}

std::optional<AssetsSet::Asset> AssetsSet::find_asset(const QString& id) const {
    const auto it = assets_by_id.constFind(id);
    if (it == assets_by_id.constEnd()) {
        return std::nullopt;
    }
    return *it;
}


bool AssetsSet::is_empty_asset(const QPixmap& asset) {
    const QImage image = asset.toImage().convertToFormat(QImage::Format_ARGB32);

    for (int y = 0; y < image.height(); ++y) {
        const QRgb* line = reinterpret_cast<const QRgb*>(image.constScanLine(y));
        for (int x = 0; x < image.width(); ++x) {
            if (qAlpha(line[x]) != 0) {
                return false;
            }
        }
    }

    return true;
}

// Lee <set>.toml (si existe) con las regiones que no se deben recortar en tiles:
//   [[sprite]]
//   name = "banco"
//   x = 32
//   y = 48
//   w = 32
//   h = 32
QList<AssetsSet::Sprite> AssetsSet::load_sprites(const QFileInfo& set_file, const QSize& set_size) {
    QList<Sprite> sprites;
    const QString path = set_file.dir().filePath(set_file.completeBaseName() + ".toml");
    if (!QFileInfo::exists(path)) {
        return sprites;
    }

    toml::table table;
    try {
        table = toml::parse_file(path.toStdString());
    } catch (const toml::parse_error& error) {
        qWarning() << "No se pudo leer" << path << ":"
                   << QString::fromStdString(std::string(error.description()));
        return sprites;
    }

    const toml::array* entries = table["sprite"].as_array();
    if (!entries) {
        return sprites;
    }

    const QRect bounds(QPoint(0, 0), set_size);
    for (const toml::node& entry: *entries) {
        const toml::table* sprite = entry.as_table();
        if (!sprite) {
            continue;
        }

        const auto name = (*sprite)["name"].value<std::string>();
        const auto x = (*sprite)["x"].value<int>();
        const auto y = (*sprite)["y"].value<int>();
        const auto w = (*sprite)["w"].value<int>();
        const auto h = (*sprite)["h"].value<int>();
        if (!name || !x || !y || !w || !h) {
            qWarning() << path << ": sprite incompleto (requiere name, x, y, w, h)";
            continue;
        }

        const QRect rect(*x, *y, *w, *h);
        if (rect.isEmpty() || !bounds.contains(rect)) {
            qWarning() << path << ": el sprite" << QString::fromStdString(*name)
                       << "queda fuera del set";
            continue;
        }
        sprites.append({QString::fromStdString(*name), rect});
    }

    return sprites;
}

void AssetsSet::add_asset_set(QListWidget* list, const QString& id, const QPixmap& set,
                              const AssetInfo& info, const QList<Sprite>& sprites) {
    for (const Sprite& sprite: sprites) {
        add_asset(list, id + ":" + sprite.name, set.copy(sprite.rect), info);
    }

    const int cols = set.width() / SOURCE_TILE_SIZE;
    const int rows = set.height() / SOURCE_TILE_SIZE;

    for (int row = 0; row < rows; ++row) {
        for (int col = 0; col < cols; ++col) {
            const QRect cell(col * SOURCE_TILE_SIZE, row * SOURCE_TILE_SIZE, SOURCE_TILE_SIZE,
                             SOURCE_TILE_SIZE);
            const bool in_sprite = std::any_of(
                    sprites.begin(), sprites.end(),
                    [&cell](const Sprite& sprite) { return sprite.rect.intersects(cell); });
            if (in_sprite) {
                continue;
            }

            const QPixmap asset = set.copy(cell);
            if (is_empty_asset(asset)) {
                continue;
            }
            // El índice se mantiene según la posición en el set, aunque se salteen vacíos
            add_asset(list, id + ":" + QString::number(row * cols + col), asset, info);
        }
    }
}

void AssetsSet::on_item_clicked(QListWidgetItem* item) {
    emit asset_selected(item->data(ID_ROLE).toString(), item->data(PIXMAP_ROLE).value<QPixmap>(),
                        item->data(INFO_ROLE).value<AssetInfo>());
}
