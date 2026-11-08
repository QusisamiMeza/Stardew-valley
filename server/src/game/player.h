#ifndef PLAYER_H
#define PLAYER_H

#include <array>
#include <cstdint>
#include <string>
#include <utility>

#include "../../../common/game_types.h"
#include "../../../common/protocol/messages.h"
#include "../config/player_config.h"
#include "persistence/game_save.h"
#include "utils/body.h"
#include "utils/position.h"
#include "utils/vitality.h"

constexpr std::size_t INVENTORY_SIZE = 9;
constexpr int MAX_UNITS = 50;

// Herramientas con las que arranca todo jugador. No es un parametro numerico:
// no sale del GameConfig.
constexpr std::array<ItemType, 4> STARTING_TOOLS = {ItemType::PICKAXE, ItemType::WATERING_CAN,
                                                    ItemType::HOE, ItemType::SWORD};

class Player {
public:
    Player(uint32_t id, std::string name, PlayerAppearance appearance, uint16_t zone_id,
           Position start, const PlayerConfig& config = {});

    PlayerSave to_save() const;
    void restore_from_save(const PlayerSave& save);
    void set_facing(Direction dir);
    const std::string& get_token_hash() const { return token_hash; }
    void set_token_hash(std::string hash) { token_hash = std::move(hash); }

    uint32_t get_id() const;
    const std::string& name() const;
    const PlayerAppearance& get_appearance() const;
    uint16_t zone_id() const;
    Position position() const;
    const Body& get_body() const;

    void set_health(uint16_t amount);

    void set_energy(uint16_t amount);

    // Deja vida y energia en la mitad del maximo. Es como despierta el
    // que no durmio en su cama (enunciado).
    void restore_half();

    void add_gold(uint32_t amount);
    void remove_gold(uint32_t amount);
    uint32_t get_gold() const;

    // Cambia la zona del jugador (lo hace World al cruzar un portal).
    void set_zone_id(uint16_t new_zone);

    // Ver portal_latched: lo usan el World para evitar el rebote entre dos
    // portales enfrentados.
    bool is_portal_latched() const;
    void set_portal_latched(bool latched);

    // Cada eje se reduce a su signo (-1, 0 o 1), asi que se permiten diagonales
    // y el modulo que mande el cliente se ignora: no puede acelerarse mandando
    // {1000, 0}. (0, 0) frena. Un valor no numerico (NaN) cuenta como 0 en ese eje.
    void set_move_input(const MoveInput& input);

    // Posicion a la que llegaria tras `delta_seconds` sin considerar limites.
    // La direccion se normaliza, asi que en diagonal no se va mas rapido.
    Position next_position(float delta_seconds) const;

    void set_position(Position new_pos);

    // Agrega objetos al inventario: primero completa las pilas que ya tienen ese
    // tipo y esa calidad, y despues abre slots vacios. Devuelve lo que NO entro
    // (0 si entro todo), asi el que llama decide si lo descarta, rechaza la
    // operacion entera o lo tira al piso.
    uint32_t add_item(ItemType type, uint32_t quantity, uint8_t quality = 0);

    // Devuelve la maxima cantidad de ese tipo y calidad que todavia entra en el inventario.
    // Ejemplo: Hay 100 de oro para agarrar pero solo puedo agarrar 30 mas hasta tener "lleno".
    uint32_t available_space_for(ItemType type, uint8_t quality = 0) const;

    // Gasta una unidad del slot equipado y lo vacia si era la ultima. False si
    // no habia nada que gastar, o si lo equipado es una herramienta: no hay
    // forma de conseguir otra, asi que gastarla seria irreversible.
    bool consume_equipped();

    // Cambia el slot equipado. El indice lo manda el cliente, asi que uno
    // fuera del inventario se ignora en vez de romper nada.
    void select_slot(uint8_t slot);

    ItemType get_current_tool() const;

    // Accion visible en el snapshot (por ejemplo, el swing de una herramienta).
    // Se limpia sola cuando termina `duration_seconds`.
    void start_action(PlayerAction action, float duration_seconds);
    void update_action(float delta_seconds);

    // Gasta energia. El enunciado: toda accion cansa al jugador.
    void spend_energy(uint16_t amount);

    // True si se quedo sin vida o sin energia. Un jugador inconsciente no
    // puede actuar: su dia termino.
    bool is_unconscious() const;

    PlayerSnapshot to_snapshot() const;

    // Vuelca el inventario completo. Solo se le manda a su propio dueño.
    Inventory to_inventory() const;


    bool operator==(const Player& other) const noexcept { return id == other.id; }

    Player(const Player&) = delete;
    Player& operator=(const Player&) = delete;
    // El copy borrado suprime el move implicito: se declara explicito porque
    // el jugador se mueve dentro del unordered_map del World.
    Player(Player&&) = default;
    Player& operator=(Player&&) = default;

private:
    uint32_t id;
    std::string player_name;
    std::string token_hash;
    PlayerAppearance appearance;
    Body body;

    /*Datos de salud y energía*/
    Vitality vitals;
    uint32_t gold = 0;

    // inventario del jugador de tamaño 9, recorrerlo sale barato
    std::array<InventorySlot, INVENTORY_SIZE> slots;
    uint8_t equipped_slot = 0;
    // Hacia donde se mueve AHORA. (0, 0) significa quieto.
    Position move_dir = Position(0.0f, 0.0f);
    // Tiles por segundo. Sale del GameConfig.
    float speed;
    // True si el jugador acaba de ser teletransportado y sigue parado sobre
    // el portal: no puede activar otro hasta despejarlo.
    bool portal_latched = false;

    PlayerAction current_action = PlayerAction::NONE;
    float action_time_left = 0.0f;

    bool is_moving() const;

    float sign_of_axis(float axis_value) const;
    // Cada eje del input se reduce a -1, 0 o 1; se permiten diagonales.
    Position sanitize_move_input(const MoveInput& input) const;
    // Precondicion: direction_vector no es (0, 0).
    Direction direction_from_vector(const Position& direction_vector) const;
};

#endif
