#ifndef TOWN_H
#define TOWN_H

#include <memory>
#include <string>
#include <unordered_map>

#include "../../config/economy_config.h"
#include "merchant/merchant.h"

class Farm;

class Town {
public:
    Town(const EconomyConfig& economy, Farm& farm);
    // Busca un NPC por su nombre
    Merchant* find_merchant(const std::string& merchant_name);

    // Vuelve a atar los comerciantes que dependen de la granja. Se usa
    // cuando la Town se mueve junto con su World.
    void rebind_farm(Farm& farm);

    Town(const Town&) = delete;
    Town& operator=(Town&) = delete;
    Town(Town&&) = default;
    Town& operator=(Town&&) = default;

private:
    std::unordered_map<std::string, std::unique_ptr<Merchant>> merchants;

    void initialize_merchants(const EconomyConfig& economy, Farm& farm);
};

#endif  // TOWN_H
