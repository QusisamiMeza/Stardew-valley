#ifndef PLAYER_H
#define PLAYER_H

#include <array>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <utility>

#include "../../../common/game_types.h"
#include "../../../common/protocol/messages.h"
#include "../config/player_config.h"
#include "persistence/game_save.h"
#include "utils/body.h"
#include "utils/item_container.h"
#include "utils/position.h"
#include "utils/tile_pos.h"
#include "utils/vitality.h"

constexpr std::size_t INVENTORY_SIZE = 9;

// Herramientas con las que arranca todo jugador. No es un parametro numerico:
// no sale del GameConfig.
constexpr std::array<ItemType, 4> STARTING_TOOLS = {ItemType::PICKAXE, ItemType::WATERING_CAN,
                                                    ItemType::HOE, ItemType::SWORD};

// Datos de la herramienta cuya acción aún no se aplicó al mundo. Se capturan
// en el momento del USE_TOOL y se ejecutan cuando el trigger dispara
// (a la mitad de la duración de la animación).
struct PendingToolUse {
    ItemType tool = ItemType::PICKAXE;
    TilePos tile;
    uint16_t zone_id = 0;
};

class Player {
public:
    Player(uint32_t id, std::string name, PlayerAppearance appearance, uint16_t zone_id,
           Position start, const PlayerConfig& config = {});

    PlayerSave to_save() const;
    void restore_from_save(const PlayerSave& save);
    void set_facing(Direction dir);
    const std::string& get_username() const { return username; }
    void set_username(std::string name) { username = std::move(name); }

    uint32_t get_id() const;
    const std::string& name() const;
    const PlayerAppearance& get_appearance() const;
    uint16_t zone_id() const;
    Position position() const;
    Body& get_body();
    const Body& get_body() const;
    uint16_t get_damage() const;

    void set_health(uint16_t amount);
    uint16_t get_health() const;
    uint16_t get_max_health() const;

    void set_energy(uint16_t amount);
    uint16_t get_energy() const;
    uint16_t get_max_energy() const;

    void boost_vitality(uint16_t percentage);

    // Deja vida y energia en la mitad del maximo. Es como despierta el
    // que no durmio en su cama (enunciado).
    void restore_half();

    // Restablece vida y energia al maximo (despertar en su propia cama).
    void restore_full();

    std::optional<uint16_t> get_bed_slot() const;
    void set_bed_slot(std::optional<uint16_t> slot);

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

    // Mientras camina, el facing lo manda el movimiento.
    void refresh_facing();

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

    // Cuenta la cantidad total de unidades que posee el jugador de un tipo de item
    // sumando todos los slots donde aparezca.
    uint32_t count_item(ItemType type) const;

    // Cuenta la cantidad de items de ese tipo con calidad igual o superior a la requerida.
    uint32_t count_item(ItemType type, Quality minimum_quality) const;

    // Cuenta la cantidad de items de ese tipo con la calidad exacta requerida.
    uint32_t count_item_exact(ItemType type, Quality exact_quality) const;

    // Remueve una cantidad de items de ese tipo del inventario.
    // Retorna false si no tiene suficiente cantidad (sin modificar nada),
    // o true si se removieron con exito.
    bool remove_item(ItemType type, uint32_t quantity);

    // Remueve items con calidad minima requerida.
    bool remove_item(ItemType type, uint32_t quantity, Quality minimum_quality);

    // Remueve items con la calidad exacta requerida.
    bool remove_item_exact(ItemType type, uint32_t quantity, Quality exact_quality);

    // Cambia el slot equipado. Se ignora si hay una accion en curso, para que
    // el slot equipado no cambie entre el inicio y el consumo de la semilla.
    // Un indice fuera del inventario tambien se ignora.
    void select_slot(uint8_t slot);

    ItemType get_current_tool() const;

    // Retorna el slot equipado actual del jugador.
    const InventorySlot& get_equipped_slot() const;

    // Copia del slot pedido. Vacio (NONE, 0) si el indice no existe.
    InventorySlot get_slot(uint8_t slot) const;

    // Saca hasta `quantity` unidades de ese slot y devuelve lo que saco. Vuelve
    // vacio si el slot no existe, no tiene nada o es una herramienta: las
    // herramientas no salen del inventario.
    InventorySlot take_from_slot(uint8_t slot, uint32_t quantity);

    // Determina si un tipo de item califica como regalo valido segun el enunciado.
    bool can_be_gifted(ItemType type) const;

    // Accion visible en el snapshot (por ejemplo, el swing de una herramienta).
    // Se limpia sola cuando termina `duration_seconds`. Resetea cualquier
    // pending anterior.
    void start_action(PlayerAction action, float duration_seconds);

    // Registra la herramienta que se va a ejecutar en `trigger_seconds`.
    // Debe llamarse después de start_action.
    void schedule_tool_use(PendingToolUse use, float trigger_seconds);

    // Avanza el timer de acción. Devuelve el PendingToolUse cuando el trigger
    // dispara (una sola vez), std::nullopt el resto del tiempo.
    std::optional<PendingToolUse> update_action(float delta_seconds);

    // True si hay una animación de herramienta en curso.
    bool is_action_in_progress() const;

    // Gasta energia. El enunciado: toda accion cansa al jugador.
    void spend_energy(uint16_t amount);

    // Distinto al set
    void take_damage(uint16_t amount);

    // True si se quedo sin vida o sin energia. Un jugador inconsciente no
    // puede actuar: su dia termino.
    bool is_unconscious() const;

    // Se llama una vez, en el momento en que el jugador pasa de consciente a
    // inconsciente (sin vida o sin energia).
    using FaintCallback = std::function<void(const Player&)>;
    void on_faint(FaintCallback callback);

    // Vida en porcentaje (0 a 100), la misma que va al snapshot.
    uint8_t get_health_percent() const;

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
    std::string username;
    PlayerAppearance appearance;
    Body body;

    /*Datos de salud y energía*/
    Vitality vitals;
    uint32_t gold = 0;

    // Inventario del jugador: 9 slots que apilan por tipo y calidad.
    ItemContainer inventory = ItemContainer(INVENTORY_SIZE);
    uint8_t equipped_slot = 0;
    // Hacia donde se mueve AHORA. (0, 0) significa quieto.
    Position move_dir = Position(0.0f, 0.0f);
    // Tiles por segundo. Sale del GameConfig.
    float speed;

    uint16_t sword_damage;
    // True si el jugador acaba de ser teletransportado y sigue parado sobre
    // el portal: no puede activar otro hasta despejarlo.
    bool portal_latched = false;
    std::optional<uint16_t> bed_slot = std::nullopt;

    PlayerAction current_action = PlayerAction::NONE;
    float action_time_left = 0.0f;

    // Herramienta diferida: se captura al iniciar la acción y se aplica al
    // mundo cuando tool_trigger_time_left llega a cero.
    float tool_trigger_time_left = 0.0f;
    std::optional<PendingToolUse> pending_tool_use;

    FaintCallback faint_callback;

    bool is_moving() const;
    void notify_fainted() const;
    bool is_tool(ItemType type) const;

    float sign_of_axis(float axis_value) const;
    // Cada eje del input se reduce a -1, 0 o 1; se permiten diagonales.
    Position sanitize_move_input(const MoveInput& input) const;
    // Precondicion: direction_vector no es (0, 0).
    Direction direction_from_vector(const Position& direction_vector) const;
};

#endif
