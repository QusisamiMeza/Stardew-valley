#ifndef STYLE_H
#define STYLE_H

#include <SDL2/SDL.h>

namespace style {

// Colores de texto
constexpr SDL_Color BROWN{60, 30, 10, 255};     // sobre paneles crema
constexpr SDL_Color CREAM{255, 228, 161, 255};  // sobre fondos oscuros y botones

// Valor de SetColorMod que deja la textura con sus colores originales
constexpr Uint8 NO_SHADE = 255;

// Geometría de sprites/menu/menu_panel.png (nine-slice de los paneles)
constexpr int PANEL_CORNER = 10;
constexpr int PANEL_STRETCH = 16;
constexpr int PANEL_PADDING = 32;
constexpr int PANEL_TITLE_GAP = 44;

// Geometría de sprites/menu/menu_slot.png (nine-slice de botones y campos)
constexpr int SLOT_CORNER = 1;
constexpr int SLOT_STRETCH = 14;
constexpr int SLOT_SCALE = 3;

}  // namespace style

#endif  // STYLE_H
