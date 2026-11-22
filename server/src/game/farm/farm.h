#ifndef FARM_H
#define FARM_H

#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "../../../../common/protocol/messages/world_snapshot.h"
#include "../utils/body.h"
#include "../utils/position.h"
#include "../utils/tile_pos.h"
#include "persistence/game_save.h"

#include "animal.h"
#include "chest.h"
#include "decoration.h"
#include "soil_tile.h"

struct AnimalDayReport {
    uint32_t ready_cows = 0;
    uint32_t ready_hens = 0;
};

class BedManager;
class Map;
class Zone;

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

    // Los cuerpos de los animales y de los cofres colocados
    void collect_bodies(std::vector<const Body*>& out) const;

    AnimalDayReport advance_animals_day();

    void configure_barn_zone(const Zone& barn_zone);

    // Determina si hay un animal en la celda y zona indicadas (para colisiones).
    bool has_animal_at(uint16_t zone_id, TilePos tile) const;

    // Celdas libres en el granero donde puede spawnear ese tipo de animal.
    std::size_t free_spawn_slots(AnimalType type) const;

    // True si entran `count` animales mas respetando tope y celdas libres.
    bool can_add_animals(AnimalType type, std::size_t count) const;

    Animal* animal_at(uint16_t zone_id, TilePos tile);
    const Animal* animal_at(uint16_t zone_id, TilePos tile) const;

    // Deja a todos los animales listos para producir (cheat).
    void feed_all_animals();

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

    // Pone un cofre vacio en esa celda. False si ya habia uno. La zona es la
    // de la casa y solo hace falta para su cuerpo: dos cuerpos chocan solo si
    // estan en la misma zona.
    bool place_chest(TilePos tile, uint16_t zone_id);

    // El cofre de esa celda, o nullptr si no hay ninguno.
    Chest* chest_at(uint16_t zone_id, TilePos tile);
    const Chest* chest_at(uint16_t zone_id, TilePos tile) const;

    const std::vector<Chest>& chests() const;

    void configure_house_zone(const Zone& house_zone);

    // Precalcula las llegadas de portales entre zonas y los slots de camas/despertar
    // para protegerlos de cofres y muebles solidos.
    void configure_protected_tiles(const Map& world_map, const BedManager& bed_manager);

    // True si la celda es critica para transitar o aparecer (portales y sus vecinos,
    // llegadas de portales, camas y sus vecinos, spawn del jugador, (5, 3) en casa).
    bool is_protected_cell(const Zone& zone, TilePos cell) const;

    std::vector<ChestSave> chests_to_save() const;

    void clear_chests();

    bool place_decoration(TilePos anchor, uint16_t zone_id, const DecorationData& data);

    void clear_decorations();

    std::optional<ItemType> remove_decoration_at(uint16_t zone_id, TilePos cell);

    bool has_decoration_at(uint16_t zone_id, TilePos cell) const;

    bool has_decoration_at(uint16_t zone_id, TilePos cell, PlacementSurface surface) const;

    bool has_solid_decoration_at(uint16_t zone_id, TilePos cell) const;

    const PlacedDecoration* decoration_at(uint16_t zone_id, TilePos cell) const;

    const std::vector<PlacedDecoration>& decorations() const;

    std::vector<DecorationSave> decorations_to_save() const;

private:
    Animal* animal_at(TilePos tile);
    const Animal* animal_at(TilePos tile) const;

    TilePos default_spawn_position(AnimalType type, std::size_t index) const;
    std::optional<TilePos> next_free_spawn_position(AnimalType type) const;
    bool is_barn_walkable_tile(TilePos tile) const;

    // Solo las celdas tratadas. Su presencia es el is_tilled.
    std::map<TilePos, SoilTile> tilled_soil;
    std::vector<Animal> animals;
    std::vector<Chest> placed_chests;
    std::vector<PlacedDecoration> placed_decorations;
    uint32_t next_object_id = 1;
    std::map<uint16_t, std::set<TilePos>> protected_tiles;
    // Vacio si el mapa no tiene casa. No se usa 0 como marca: es un id valido.
    std::optional<uint16_t> house_zone_id;
    uint16_t barn_zone_id = 0;
    TilePos cow_spawn_base{2, 2};
    TilePos hen_spawn_base{2, 3};
    std::vector<TilePos> barn_walkable_tiles;
    std::vector<TilePos> barn_spawn_candidates;
};

#endif  // FARM_H
