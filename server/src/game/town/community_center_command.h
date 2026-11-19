#ifndef COMMUNITY_CENTER_COMMAND_H
#define COMMUNITY_CENTER_COMMAND_H

#include <cstdint>
#include <map>
#include <string>

#include "../../../../common/protocol/protocol_enums.h"

#include "donation_service.h"

class World;

// Procesa el comando de chat /donar para realizar entregas al centro comunitario.
class CommunityCenterCommand {
public:
    explicit CommunityCenterCommand(World& world);

    CommunityCenterCommand(const CommunityCenterCommand&) = delete;
    CommunityCenterCommand& operator=(const CommunityCenterCommand&) = delete;
    CommunityCenterCommand(CommunityCenterCommand&&) noexcept = default;
    CommunityCenterCommand& operator=(CommunityCenterCommand&&) noexcept = default;

    // Ejecuta el comando /donar recibido con los argumentos indicados.
    std::string execute(uint32_t player_id, const std::string& arguments);

private:
    World& world;
    DonationService donation_service;
    std::map<std::string, BundleType> bundle_aliases;
    std::map<std::string, ItemType> item_aliases;

    void initialize_aliases();
    std::string handle_gold_donation(uint32_t player_id, const std::string& amount_string);
    std::string handle_item_donation(uint32_t player_id, const std::string& bundle_name,
                                     const std::string& item_name,
                                     const std::string& quantity_string);
};

#endif  // COMMUNITY_CENTER_COMMAND_H
