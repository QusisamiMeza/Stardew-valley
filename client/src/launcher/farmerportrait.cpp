#include "farmerportrait.h"

#include <QPainter>

namespace {
constexpr int kCanvasWidth = 20;
constexpr int kCanvasHeight = 36;
constexpr QPoint kBody(2, 4);
}  // namespace

FarmerPortrait::FarmerPortrait():
        baseSheet(":/images/farmer_base.png"),
        hatSheet(":/images/hats.png"),
        hairSheet(":/images/hairstyles.png"),
        shirtSheet(":/images/shirts.png"),
        pantsSheet(":/images/pants.png") {}

QPixmap FarmerPortrait::render(const PlayerAppearance& look) const {
    QPixmap canvas(kCanvasWidth, kCanvasHeight);
    canvas.fill(Qt::transparent);

    QPainter painter(&canvas);
    painter.drawPixmap(kBody, baseSheet, QRect(0, 672, 16, 32));
    painter.drawPixmap(kBody, pantsSheet,
                       QRect((look.pants % 10) * 192, (look.pants / 10) * 688, 16, 32));
    painter.drawPixmap(kBody + QPoint(4, 16), shirtSheet,
                       QRect((look.shirt % 16) * 8, (look.shirt / 16) * 32, 8, 8));
    painter.drawPixmap(kBody, baseSheet, QRect(96, 672, 16, 32));  // brazos
    painter.drawPixmap(kBody + QPoint(0, 1), hairSheet,
                       QRect((look.hair % 16) * 16, (look.hair / 16) * 96, 16, 32));
    if (look.hat > 0) {
        const int hat = look.hat - 1;
        painter.drawPixmap(kBody + QPoint(-2, -4), hatSheet,
                           QRect((hat % 12) * 20, (hat / 12) * 80, 20, 20));
    }
    painter.end();
    return canvas;
}
