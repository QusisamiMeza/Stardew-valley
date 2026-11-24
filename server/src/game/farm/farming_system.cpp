#include "farming_system.h"

#include <iostream>

void FarmingSystem::till(Farm& farm, Player& player_ref, const Zone& zone, TilePos tile,
                         uint16_t energy_cost, GameEventLog& events) const {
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

    // Los muebles se ponen antes de arar: no se puede labrar debajo de uno.
    if (farm.furniture_at(zone.id(), tile) != nullptr) {
        return;
    }

    farm.till(tile);
    // La energia se cobra al final y solo si la accion se hizo.
    player_ref.spend_energy(energy_cost);

    events.record(GameEvent{.type = GameEventType::SOIL_TILLED,
                            .actor_id = player_ref.get_id(),
                            .zone_id = zone.id(),
                            .tile_x = tile.x,
                            .tile_y = tile.y});

    std::cout << "Jugador " << player_ref.get_id() << " ara la celda (" << tile.x << ", " << tile.y
              << ")\n";
}

void FarmingSystem::water(Farm& farm, Player& player_ref, const Zone& zone, TilePos tile,
                          uint16_t energy_cost, uint16_t elapsed_minutes,
                          GameEventLog& events) const {
    if (zone.type() != ZoneType::FARM) {
        return;
    }

    // Regar el pasto no existe: solo se riega tierra tratada. Y una celda
    // tratada nunca es solida, asi que no hace falta chequearlo aparte.
    if (!farm.is_tilled(tile)) {
        return;
    }

    if (!farm.water(tile, elapsed_minutes)) {
        return;
    }

    player_ref.spend_energy(energy_cost);

    events.record(GameEvent{.type = GameEventType::SOIL_WATERED,
                            .actor_id = player_ref.get_id(),
                            .zone_id = zone.id(),
                            .tile_x = tile.x,
                            .tile_y = tile.y});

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

    // Defensa extra: un save viejo podria traer tierra labrada con un mueble
    // encima. No se siembra debajo de un mueble aunque la celda este labrada.
    if (farm.furniture_at(zone.id(), tile) != nullptr) {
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


void FarmingSystem::harvest(Farm& farm, Player& player_ref, const Zone& zone, TilePos tile,
                            uint16_t energy_cost, Rng& rng, GameEventLog& events) const {
    if (zone.type() != ZoneType::FARM) {
        return;
    }

    const CropData* data = crop_data(farm.crop_at(tile));
    if (data == nullptr) {
        return;
    }

    if (!farm.is_ready_to_harvest(tile)) {
        return;
    }


    const Quality level = farm.product_quality_at(tile, rng.roll(quality::LUCK_SIDES));
    const auto raw_level = static_cast<uint8_t>(level);

    if (player_ref.available_space_for(data->product, raw_level) == 0) {
        return;
    }

    player_ref.add_item(data->product, 1, raw_level);
    farm.harvest(tile);
    // La energia se cobra al final y solo si la accion se hizo.
    player_ref.spend_energy(energy_cost);

    events.record(GameEvent{.type = GameEventType::CROP_HARVESTED,
                            .actor_id = player_ref.get_id(),
                            .zone_id = zone.id(),
                            .tile_x = tile.x,
                            .tile_y = tile.y});

    std::cout << "Jugador " << player_ref.get_id() << " cosecha " << crop_name(data->type)
              << " de calidad " << quality::name_of(level) << " en la celda (" << tile.x << ", "
              << tile.y << ")\n";
}
