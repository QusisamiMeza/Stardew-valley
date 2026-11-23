#ifndef CLINT_H
#define CLINT_H

#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "../../../../common/protocol/protocol_enums.h"
#include "../../dungeon/mineral_catalog.h"
#include "../../player.h"

#include "merchant.h"

class Clint: public Merchant {
public:
    Clint();
    explicit Clint(MarketPricingPtr pricing);
    explicit Clint(MineralCatalog catalog);
    Clint(MineralCatalog catalog, MarketPricingPtr pricing);

    ~Clint() override = default;

    const std::string& get_name() const override;
    std::string greeting() const override;
    std::string handle_command(Player& player, const std::string& command_name,
                               const std::string& arguments) override;

    Clint(const Clint&) = delete;
    Clint& operator=(const Clint&) = delete;

private:
    using CommandHandler = std::function<std::string(Player&, const std::string&)>;

    std::string merchant_name;
    MineralCatalog catalog;
    std::unordered_map<std::string, CommandHandler> command_handlers;
    std::unordered_map<std::string, ItemType> mineral_aliases;

    void register_handlers();
    void register_aliases();

    std::optional<ItemType> resolve_mineral_alias(const std::string& alias) const;
    std::string handle_catalog_query(Player& player, const std::string& arguments) const;
    std::string handle_sell(Player& player, const std::string& arguments) const;
};

#endif  // CLINT_H
