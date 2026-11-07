#include "farming_system.h"

#include <iostream>

void FarmingSystem::till(Farm& farm, Player& player_ref, const Zone& zone, TilePos tile,
                         uint16_t energy_cost) const {
    // La granja es el unico sitio donde se puede tratar el suelo.
    if (zone.type() != ZoneType::FARM) {
        return;
    }

    // No se ara sobre el agua, un arbol ni una pared.
    if (zone.is_solid_at(tile.x, tile.y)) {
        return;
    }

    // Arar dos veces la misma celda no hace nada, y sobre todo no se cobra.
    if (farm.is_tilled(tile)) {
        return;
    }

    farm.till(tile);
    // La energia se cobra al final y solo si la accion se hizo.
    player_ref.spend_energy(energy_cost);

    std::cout << "Jugador " << player_ref.get_id() << " ara la celda (" << tile.x << ", " << tile.y
              << ")\n";
}

void FarmingSystem::water(Farm& farm, Player& player_ref, const Zone& zone, TilePos tile,
                          uint16_t energy_cost) const {
    if (zone.type() != ZoneType::FARM) {
        return;
    }

    // Regar el pasto no existe: solo se riega tierra tratada. Y una celda
    // tratada nunca es solida, asi que no hace falta chequearlo aparte.
    if (!farm.is_tilled(tile)) {
        return;
    }

    // Ya estaba mojada: no se vuelve a cobrar.
    if (farm.is_watered(tile)) {
        return;
    }

    farm.water(tile);
    player_ref.spend_energy(energy_cost);

    // Regar tierra arada sin nada plantado es valido, asi que el mensaje
    // cambia segun si hay algo creciendo ahi.
    const CropType planted = farm.crop_at(tile);
    if (planted == CropType::NONE) {
        std::cout << "Jugador " << player_ref.get_id() << " riega la celda vacia (" << tile.x
                  << ", " << tile.y << ")\n";
    } else {
        std::cout << "Jugador " << player_ref.get_id() << " riega la " << crop_name(planted)
                  << " de la celda (" << tile.x << ", " << tile.y << ")\n";
    }
}

void FarmingSystem::plant(Farm& farm, Player& player_ref, const Zone& zone, TilePos tile,
                          CropType crop, uint16_t energy_cost) const {
    if (zone.type() != ZoneType::FARM) {
        return;
    }

    // Sin tierra tratada no se planta: lo dice el enunciado. Y una celda
    // tratada nunca es solida, asi que no hace falta chequearlo aparte.
    if (!farm.is_tilled(tile)) {
        return;
    }

    // No se planta encima de lo que ya esta creciendo.
    if (farm.crop_at(tile) != CropType::NONE) {
        return;
    }

    // Semilla que no esta en la tabla: no deberia llegar desde el switch, pero
    // si llega no se gasta nada.
    if (crop_data(crop) == nullptr) {
        return;
    }

    farm.plant(tile, crop);
    player_ref.consume_equipped();
    player_ref.spend_energy(energy_cost);

    std::cout << "Jugador " << player_ref.get_id() << " planta " << crop_name(crop)
              << " en la celda (" << tile.x << ", " << tile.y << ")\n";
}
