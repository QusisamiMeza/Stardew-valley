#include "ui/assets_set.h"

#include <QDebug>
#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QList>
#include <QPair>
#include <string>

#include <toml++/toml.hpp>

const int ID_ROLE = Qt::UserRole;
const int PIXMAP_ROLE = Qt::UserRole + 1;
const int INFO_ROLE = Qt::UserRole + 2;

const QString WORLD_DIR = "world";

const char* const CATEGORY_PROPERTY = "category";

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
            if (const auto asset_id = id.value<std::string>()) {
                collision_by_id.insert(QString::fromStdString(*asset_id), collision);
            }
        }
    }
}

void AssetsSet::load_assets() {
    const QDir root(QDir(assets_path).filePath(WORLD_DIR));

    QStringList categories;
    QDirIterator subdirs(root.path(), QDir::Dirs | QDir::NoDotAndDotDot,
                         QDirIterator::Subdirectories);
    while (subdirs.hasNext()) {
        const QString dir = subdirs.next();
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
            AssetInfo asset_info = info;
            if (asset_info.collision != Collision::NONE && collision_by_id.contains(id)) {
                asset_info.collision = collision_by_id.value(id);
            }

            if (asset_info.entity && asset_info.entity->kind == EntityKind::NPC) {
                asset_info.entity->label = npc_label(id);
            }

            if (asset_info.entity && (asset_info.entity->kind == EntityKind::PORTAL ||
                                      asset_info.entity->kind == EntityKind::BUNDLE ||
                                      asset_info.entity->kind == EntityKind::TRAP)) {
                asset_info.entity->label = label_from_file_name(id);
            }

            add_asset(list, id, pixmap, asset_info);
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
    list->setProperty(CATEGORY_PROPERTY, category);

    addTab(list, tab_title(category));

    return list;
}

QString AssetsSet::tab_title(const QString& category) const {
    if (!is_zone_category(category)) {
        return "general_ground";
    }

    return category.section('/', 1).replace("/", " / ");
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

void AssetsSet::show_zone_assets(ZoneType zone) {
    for (int i = 0; i < count(); ++i) {
        auto* list = static_cast<QListWidget*>(widget(i));
        const bool visible = belongs_to_zone(list->property(CATEGORY_PROPERTY).toString(), zone);
        setTabVisible(i, visible);
        if (!visible) {
            list->clearSelection();  // se descarta la selección de una pestaña que no pertenece a
                                     // la zona
        }
    }
}

void AssetsSet::on_item_clicked(QListWidgetItem* item) {
    emit asset_selected(item->data(ID_ROLE).toString(), item->data(PIXMAP_ROLE).value<QPixmap>(),
                        item->data(INFO_ROLE).value<AssetInfo>());
}
