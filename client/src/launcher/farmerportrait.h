#ifndef FARMERPORTRAIT_H
#define FARMERPORTRAIT_H

#include <QPixmap>

#include "../../../common/game_types.h"

class FarmerPortrait {
public:
    FarmerPortrait();
    // Imagen del granjero con esa apariencia
    QPixmap render(const PlayerAppearance& look) const;

private:
    QPixmap baseSheet;
    QPixmap hatSheet;
    QPixmap hairSheet;
    QPixmap shirtSheet;
    QPixmap pantsSheet;
};

#endif  // FARMERPORTRAIT_H
