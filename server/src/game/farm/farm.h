#ifndef FARM_H
#define FARM_H

#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <vector>

#include "../../../../common/protocol/messages/world_snapshot.h"
#include "../utils/position.h"
#include "../utils/tile_pos.h"
#include "persistence/game_save.h"

#include "animal.h"
#include "soil_tile.h"

struct AnimalDayReport {
    uint32_t ready_cows = 0;
    uint32_t ready_hens = 0;
};

// El estado de la granja de una partida.
//
// la Zone es el terreno tal como lo escribieron en el .toml
// y no cambia nunca; la Farm es lo que los jugadores le hicieron encima.
// Por eso vive en el server y el cliente no la tiene: la
// recibe ya digerida en el snapshot.
//
// Solo guarda las celdas tratadas y los animales.
class Farm {
public:
    std::vector<FarmTileSave> to_save() const;
    void restore(const std::vector<FarmTileSave>& tiles);

    std::vector<AnimalSave> animals_to_save() const;
    void restore_animals(const std::vector<AnimalSave>& animals);

    bool add_animal(AnimalType type);
    bool add_animal(AnimalType type, TilePos pos);
    bool remove_animal(AnimalType type);

    std::size_t animal_count(AnimalType type) const;
    std::size_t animal_capacity(AnimalType type) const;
    std::size_t ready_animal_count(AnimalType type) const;

    // Recolecta hasta `quantity` productos del tipo indicado. Devuelve cuantos
    // animales efectivamente pasaron a no estar listos.
    std::size_t collect_ready(AnimalType type, std::size_t quantity);

    const std::vector<Animal>& get_animals() const;

    // Busca los animales dentro del radio de alcance del jugador (igual que con los NPCs)
    std::vector<Animal*> find_animals_in_reach(Position player_pos, float reach);
    std::vector<const Animal*> find_animals_in_reach(Position player_pos, float reach) const;

    AnimalDayReport advance_animals_day();

    Animal* animal_at(TilePos tile);
    const Animal* animal_at(TilePos tile) const;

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

    // La calidad con la que saldria el producto de esa celda con la tirada de
    // suerte dada
    Quality product_quality_at(TilePos tile, uint8_t luck_roll) const;

    // Cierra el dia de la granja: los cultivos que tomaron el agua que pedian
    // crecen un dia y despues la tierra se seca.
    void advance_day();

    void fill_snapshot(WorldSnapshot& out, uint16_t elapsed_minutes) const;

    // Los surcos de la partida, para volcarlos al snapshot.
    const std::map<TilePos, SoilTile>& soil() const;

private:
    TilePos default_spawn_position(AnimalType type, std::size_t index) const;

    // Solo las celdas tratadas. Su presencia es el is_tilled.
    std::map<TilePos, SoilTile> tilled_soil;
    std::vector<Animal> animals;
};

#endif  // FARM_H
