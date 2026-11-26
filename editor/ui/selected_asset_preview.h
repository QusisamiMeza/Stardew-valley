#ifndef SELECTED_ASSET_PREVIEW_H
#define SELECTED_ASSET_PREVIEW_H

#include <QPixmap>
#include <QWidget>

class QLabel;

class SelectedAssetPreview: public QWidget {
    Q_OBJECT

public:
    explicit SelectedAssetPreview(QWidget* parent = nullptr);

    void show_asset(const QPixmap& pixmap);
    void clear();

private:
    QLabel* image;
};

#endif  // SELECTED_ASSET_PREVIEW_H
