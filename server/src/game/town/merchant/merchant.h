#ifndef MERCHANT_H
#define MERCHANT_H

#include <functional>
#include <memory>
#include <string>

#include "../../../../../common/protocol/protocol_enums.h"
#include "../../player.h"
#include "../market_pricing.h"

struct CatalogItem {
    ItemType type = ItemType::NONE;
    std::string name;
    std::string command_alias;
};

// Resultado de un comando: el texto que se le muestra al jugador y si el
// comando se ejecuto de verdad (por ejemplo, si la compra se concreto).
// El chat usa `ok` para cobrar energia solo cuando la accion tuvo exito.
struct MerchantResult {
    bool ok = false;
    std::string message;
};

using MerchantCommandHandler = std::function<MerchantResult(Player&, const std::string&)>;

class Merchant {
public:
    virtual const std::string& get_name() const = 0;

    virtual std::string greeting() const = 0;

    // API de texto: ejecuta el comando y descarta el flag de exito. Se mantiene
    // para los llamadores que solo muestran el mensaje.
    std::string handle_command(Player& player, const std::string& command_name,
                               const std::string& arguments);

    virtual MerchantResult run_command(Player& player, const std::string& command_name,
                                       const std::string& arguments) = 0;

    virtual ~Merchant() = default;

    virtual void advance_day() {}

    Merchant(const Merchant&) = delete;
    Merchant& operator=(const Merchant&) = delete;

protected:
    Merchant();
    explicit Merchant(MarketPricingPtr pricing);

    const MarketPricingPtr& pricing() const;

private:
    MarketPricingPtr market_pricing;
};

#endif  // MERCHANT_H
