#ifndef PROTOCOL_ENUMS_H
#define PROTOCOL_ENUMS_H

#include <cstdint>

#include "../game_types.h"  // Direction vive en el dominio (game_types.h)

// --- Opcodes y respuestas de red ---

enum class CommandType : uint8_t {
    CREATE_GAME = 0x01,
    JOIN_GAME = 0x02,
    MOVE_INPUT = 0x03,
    ACTION = 0x04,
    CHAT = 0x05,
    END_DAY_OK = 0x06,
    CHEAT = 0x07,
    LIST_WORLDS = 0x08,
    LIST_GAMES = 0x09,
    ENABLE_MULTIPLAYER = 0x0A,
};

enum class ServerEventType : uint8_t {
    JOIN_RESPONSE = 0x01,
    WORLD_SNAPSHOT = 0x02,
    CHAT_BROADCAST = 0x03,
    DAY_ENDED = 0x04,
    GAME_OVER = 0x05,
    INVENTORY_UPDATE = 0x06,
    WORLD_LIST = 0x07,
    GAME_LIST = 0x08,
    MULTIPLAYER_STATUS = 0x09,
    GAME_EVENTS = 0x0A,
    COMMUNITY_CENTER_STATUS = 0x0B,
    CHEST_CONTENTS = 0x0C
};

enum class GameEventType : uint8_t {
    SOIL_TILLED = 0x01,
    SOIL_WATERED = 0x02,
    ROCK_HIT = 0x03,
    ROCK_BROKEN = 0x04,
    ENEMY_HIT = 0x05,
    ENEMY_KILLED = 0x06,
    CROP_HARVESTED = 0x07,
    MILK_COLLECTED = 0x08,
    EGG_COLLECTED = 0x09,
    ITEM_PURCHASED = 0x0A,
    BUNDLE_COMPLETED = 0x0B,
    PLAYER_FAINTED = 0x0C,
    GIFT_RECEIVED = 0x0D,
    DAY_STARTED = 0x0E,
    GAME_WON = 0x0F
};

enum class JoinStatus : uint8_t {
    SUCCESS = 0x00,
    GAME_NOT_FOUND = 0x01,
    GAME_FULL = 0x02,
    INVALID_NAME = 0x03,           // nombre vacio, solo espacios o demasiado largo
    NOT_AUTHORIZED = 0x04,         // token/identidad no habilitada para esa partida
    GAME_ALREADY_EXISTS = 0x05,    // ya hay una partida activa o guardada con ese codigo
    PLAYER_NAME_TAKEN = 0x06,      // ese nombre de personaje ya esta en uso en la partida
    USER_ALREADY_CONNECTED = 0x07  // la cuenta de usuario ya esta jugando en el servidor
};


// --- Tipos del dominio del juego ---

enum class EnemyType : uint8_t {
    SKELETON = 0x01,
    ORC = 0x02,
    MALE_VAMPIRE = 0x03,
    FEMALE_VAMPIRE = 0x04,
    SKULL = 0x05
};

enum class EnemyAction : uint8_t {
    NONE = 0x00,
    IDLE = 0x00,
    MOVE = 0x01,
    ATTACK = 0x02,
    HURT = 0x03,
    DEATH = 0x04,
    DEAD = 0x04
};

enum class EnemyState : uint8_t {
    NONE = 0x00,  // sin estado especial (enemigos normales)
    RAGE = 0x01   // p.ej. el vampiro cuando muere su vampirita
};

// Quizás como ya está semilla en ItemType, se podría sacar.
enum class CropType : uint8_t {
    NONE = 0x00,
    STRAWBERRY = 0x01,
    GREEN_ONION = 0x02,
    POTATO = 0x03,
    PUMPKIN = 0x04
};

enum class AnimalType : uint8_t { NONE = 0x00, COW = 0x01, HEN = 0x02 };

enum class ObjectType : uint8_t { CHEST = 0x01, BED = 0x02, FURNITURE = 0x03, SPIKE_TRAP = 0x04 };

enum class TrapType : uint8_t { SPIKES = 0x00, FLAMETHROWER = 0x01 };

enum class BundleType : uint8_t {
    CROPS = 0x01,            // set de cultivos
    METALS = 0x02,           // set de metales
    ANIMAL_PRODUCTS = 0x03,  // set de productos animales
    COMBAT = 0x04,           // set de pelea
    MONEY = 0x05             // set de dinero
};

enum class ItemType : uint8_t {
    NONE = 0x00,  // slot vacio

    // Herramientas del jugador que no se sacan del inventario.
    PICKAXE = 0x01,
    WATERING_CAN = 0x02,
    HOE = 0x03,
    SWORD = 0x04,

    COAL = 0x05,
    LAPIS = 0x06,
    SILVER = 0x07,
    GOLD = 0x08,
    MILK = 0x09,
    EGG = 0x0A,

    // Semillas
    STRAWBERRY_SEED = 0x0B,
    POTATO_SEED = 0x0C,
    GREEN_ONION_SEED = 0x0D,
    PUMPKIN_SEED = 0x0E,

    // La fruta ya cosechada
    STRAWBERRY = 0x0F,
    POTATO = 0x10,
    GREEN_ONION = 0x11,
    PUMPKIN = 0x12,

    // Cofre sin colocar: se lleva en el inventario hasta ponerlo en la casa.
    CHEST = 0x13,

    // Decoraciones que vende Robin. Se llevan en el inventario y se colocan
    // en la casa o en la granja.
    FURNITURE_TABLE = 0x14,
    FURNITURE_CHAIR = 0x15,
    FURNITURE_LAMP = 0x16,
    FURNITURE_RUG = 0x17,
    FURNITURE_PLANT = 0x18,
    FURNITURE_PAINTING = 0x19,
    FURNITURE_VASE = 0x1A,
    FURNITURE_BOX = 0x1B,
    FURNITURE_SIGN = 0x1C,
    FURNITURE_SMALL_BENCH = 0x1D,
    FURNITURE_DECORATION = 0x1E,
    FURNITURE_SHRUB = 0x1F,
    FURNITURE_STATUE = 0x20,

    // Cama sin colocar: cada jugador arranca con una y la coloca en la casa.
    BED = 0x21,

    // Centinela para validar valores guardados. Actualizar al agregar items.
    LAST = BED
};

enum class Quality : uint8_t {
    BASE = 0x00,       // sin particularidad visual, x1
    GOOD = 0x01,       // simbolo plateado, x1,25
    EXCELLENT = 0x02,  // simbolo dorado, x2
    AMAZING = 0x03,    // simbolo violeta, x4
    PERFECT = 0x04     // contorno blanco, x8
};

enum class ActionType : uint8_t {
    USE_TOOL = 0x01,
    INTERACT = 0x02,
    GIVE_GIFT = 0x03,
    SELECT_SLOT = 0x04,
    DEPOSIT_ITEM = 0x05,
    WITHDRAW_ITEM = 0x06
};

enum class ChatMessageType : uint8_t {
    PUBLIC = 0x01,       // broadcast a todos los jugadores (mensajes publicos)
    PRIVATE = 0x02,      // a un jugador puntual con @ (mensajes privados)
    NPC_COMMAND = 0x03,  // comando a un comerciante, ej. /comprar vacas 2
    SYSTEM_INFO = 0x04   // aviso del sistema/servidor, ej. "El dia ha terminado."
};

// --- Cheats ---

enum class CheatType : uint8_t {
    SET_HEALTH = 0x01,             // value = cantidad de vida
    SET_ENERGY = 0x02,             // value = cantidad de energia
    ADD_GOLD = 0x03,               // value = delta de oro (con signo)
    COMPLETE_BUNDLE = 0x04,        // value = id de bundle (static_cast<uint8_t>(BundleType))
    COMPLETE_ALL_BUNDLES = 0x05,   // sin parametro (value ignorado)
    ADVANCE_DUNGEON_LEVEL = 0x06,  // value = niveles a subir (con signo, permite bajar)
    WATER_ALL_CROPS = 0x07,        // sin parametro (value ignorado)
    FEED_ALL_ANIMALS = 0x08,       // sin parametro (value ignorado)
    ADVANCE_DAY = 0x09             // value = cantidad de dias a avanzar
};

#endif  // PROTOCOL_ENUMS_H
