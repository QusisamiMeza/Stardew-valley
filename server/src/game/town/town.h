#ifndef TOWN_H
#define TOWN_H

#include <memory>
#include <unordered_map>
#include "../../config/economy_config.h"
#include "merchant/merchant.h"

class Town {
    public:
        explicit Town(const EconomyConfig& economy);
        // Busca un NPC por su nombre
        Merchant* find_merchant(const std::string& merchant_name);

        Town(const Town&) = delete;
        Town& operator=(Town&) = delete;
        Town(Town&&) = default;
        Town& operator=(Town&&) = default;

    private:
        std::unordered_map<std::string, std::unique_ptr<Merchant>> merchants;

        void initialize_merchants(const EconomyConfig& economy);
};

#endif // TOWN_H
