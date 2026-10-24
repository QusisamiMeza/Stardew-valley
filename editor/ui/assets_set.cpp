#include "ui/assets_set.h"

#include <QDir>
#include <QDirIterator>
#include <QPixmap>

static constexpr int ID_ROLE = Qt::UserRole;
static constexpr int PIXMAP_ROLE = Qt::UserRole + 1;
static constexpr int INFO_ROLE = Qt::UserRole + 2;

AssetsSet::AssetsSet(const QString &assets_path, QWidget *parent):
        QTabWidget(parent), assets_path(assets_path) {
    load_assets();
}

void AssetsSet::load_assets() {
    const QDir root(assets_path);

    QStringList categories;
    QDirIterator it(assets_path, QDir::Dirs | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString dir = it.next();
        if (!QDir(dir).entryList({"*.png"}, QDir::Files).isEmpty()) {
            categories << root.relativeFilePath(dir);
        }
    }
    categories.sort();

    for (const QString &category : categories) {
        QListWidget *list = create_tab(category);
        const AssetInfo info = get_asset_info(category);

        const QFileInfoList files = QDir(root.filePath(category))
                .entryInfoList({"*.png"}, QDir::Files, QDir::Name);
        for (const QFileInfo &file : files) {
            const QPixmap pixmap(file.filePath());
            if (pixmap.isNull()) {
                continue;
            }

            const QString id = category + "/" + file.completeBaseName();
            if (file.completeBaseName().endsWith("_set")) {
                add_asset_set(list, id, pixmap, info);
            } else {
                add_asset(list, id, pixmap, info);
            }
        }
    }
}

QListWidget *AssetsSet::create_tab(const QString &category) {
    auto *list = new QListWidget(this);
    list->setViewMode(QListView::IconMode);
    list->setIconSize(QSize(ICON_SIZE, ICON_SIZE));
    list->setResizeMode(QListView::Adjust);
    list->setMovement(QListView::Static);
    list->setSpacing(4);
    connect(list, &QListWidget::itemClicked, this, &AssetsSet::on_item_clicked);

    QString title = category;
    addTab(list, title.replace("/", " / "));
    return list;
}

void AssetsSet::add_asset(QListWidget *list, const QString &id, const QPixmap &asset,
                          const AssetInfo &info) {
    const QPixmap icon = asset.scaled(ICON_SIZE, ICON_SIZE, Qt::KeepAspectRatio, Qt::FastTransformation);

    auto *item = new QListWidgetItem(QIcon(icon), QString(), list);
    item->setData(ID_ROLE, id);
    item->setData(PIXMAP_ROLE, asset);
    item->setData(INFO_ROLE, QVariant::fromValue(info));
}


bool AssetsSet::is_empty_asset(const QPixmap &asset) {
    const QImage image = asset.toImage().convertToFormat(QImage::Format_ARGB32);

    for (int y = 0; y < image.height(); ++y) {
        const QRgb *line = reinterpret_cast<const QRgb *>(image.constScanLine(y));
        for (int x = 0; x < image.width(); ++x) {
            if (qAlpha(line[x]) != 0) {
                return false;
            }
        }
    }
    
    return true;
}

void AssetsSet::add_asset_set(QListWidget *list, const QString &id, const QPixmap &set,
                              const AssetInfo &info) {
    const int cols = set.width() / SOURCE_TILE_SIZE;
    const int rows = set.height() / SOURCE_TILE_SIZE;
    
    for (int row = 0; row < rows; ++row) {
        for (int col = 0; col < cols; ++col) {
            const QPixmap asset = set.copy(col * SOURCE_TILE_SIZE, row * SOURCE_TILE_SIZE,
                                          SOURCE_TILE_SIZE, SOURCE_TILE_SIZE);
            if (is_empty_asset(asset)) {
                continue;
            }
            // El índice se mantiene según la posición en el set, aunque se salteen vacíos
            add_asset(list, id + ":" + QString::number(row * cols + col), asset, info);
        }
    }
}

void AssetsSet::on_item_clicked(QListWidgetItem *item) {
    emit asset_selected(item->data(ID_ROLE).toString(), item->data(PIXMAP_ROLE).value<QPixmap>(),
                        item->data(INFO_ROLE).value<AssetInfo>());
}
