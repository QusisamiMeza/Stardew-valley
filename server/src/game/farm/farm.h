#ifndef FARM_H
#define FARM_H

#include <cstdint>
#include <map>
#include <vector>

#include "../../../../common/protocol/messages/world_snapshot.h"
#include "../utils/tile_pos.h"
#include "persistence/game_save.h"

#include "soil_tile.h"

// Los surcos de la granja de una partida.
//
// la Zone es el terreno tal como lo escribieron en el .toml
// y no cambia nunca; la Farm es lo que los jugadores le hicieron encima.
// Por eso vive en el server y el cliente no la tiene: la
// recibe ya digerida en el snapshot.
//
// Solo guarda las celdas tratadas
class Farm {
public:
    std::vector<FarmTileSave> to_save() const;
    void restore(const std::vector<FarmTileSave>& tiles);

    // Determina si la celda ya fue tratada.
    bool is_tilled(TilePos tile) const;

    // Trata la celda. Sobre una celda ya arada no hace nada: no se pisa el
    // cultivo que pudiera estar creciendo encima.
    void till(TilePos tile);

    // Determina si la celda esta arada y regada hoy.
    bool is_watered(TilePos tile) const;

    bool is_ready_to_harvest(TilePos tile) const;

    // Riega la celda si esta pidiendo agua en ese momento del dia
    bool water(TilePos tile, uint16_t elapsed_minutes);

    // Deja la cuota de riego del dia cumplida en toda la granja (cheat).
    void water_all();

    // Lo que esta creciendo en la celda, o CropType::NONE si no hay nada (o si
    // la celda no esta arada).
    CropType crop_at(TilePos tile) const;

    // Planta en la celda. No hace nada si la celda no esta arada o si ya tiene
    // algo creciendo: una semilla no reemplaza al cultivo de otro.
    void plant(TilePos tile, CropType crop);

    // Levanta la cosecha de la celda: la deja vacia o lista para rebrotar. No
    // valida que este lista, eso lo pregunta is_ready_to_harvest.
    void harvest(TilePos tile);

    // Cierra el dia de la granja: los cultivos que tomaron el agua que pedian
    // crecen un dia y despues la tierra se seca.
    void advance_day();

    void fill_snapshot(WorldSnapshot& out, uint16_t elapsed_minutes) const;

    // Los surcos de la partida, para volcarlos al snapshot.
    const std::map<TilePos, SoilTile>& soil() const;

private:
    // Solo las celdas tratadas. Su presencia es el is_tilled.
    std::map<TilePos, SoilTile> tilled_soil;
};

#endif  // FARM_H
