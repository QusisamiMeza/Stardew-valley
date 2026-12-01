#include "ui/selected_asset_preview.h"

#include <QHBoxLayout>
#include <QLabel>

const int PREVIEW_SIZE = 32;

SelectedAssetPreview::SelectedAssetPreview(QWidget* parent): QWidget(parent), image(new QLabel) {
    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    image->setFixedSize(PREVIEW_SIZE, PREVIEW_SIZE);
    image->setFrameShape(QFrame::Box);
    image->setAlignment(Qt::AlignCenter);

    layout->addWidget(new QLabel("Asset seleccionado:", this));
    layout->addWidget(image);
    layout->addStretch();
}

void SelectedAssetPreview::show_asset(const QPixmap& pixmap) {
    const QSize inner_size = image->contentsRect().size();
    image->setPixmap(pixmap.scaled(inner_size, Qt::KeepAspectRatio, Qt::FastTransformation));
}

void SelectedAssetPreview::clear() { image->clear(); }
