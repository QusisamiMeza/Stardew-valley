#ifndef PROTOCOL_ENUMS_H
#define PROTOCOL_ENUMS_H

#include <cstdint>

// --- Opcodes y respuestas de red ---

enum class CommandType : uint8_t {
    CREATE_GAME = 0x01,
    JOIN_GAME   = 0x02,
    MOVE_INPUT  = 0x03,
    ACTION      = 0x04,
    CHAT        = 0x05,
    END_DAY_OK  = 0x06
};

enum class ServerEventType : uint8_t {
    JOIN_RESPONSE  = 0x01,
    WORLD_SNAPSHOT = 0x02,
    CHAT_BROADCAST = 0x03,
    DAY_ENDED      = 0x04,
    GAME_OVER      = 0x05
};

enum class JoinStatus : uint8_t {
    SUCCESS        = 0x00,
    GAME_NOT_FOUND = 0x01,
    GAME_FULL      = 0x02,
    INVALID_NAME   = 0x03
};


// --- Tipos del dominio del juego ---

enum class Direction : uint8_t {
    UP    = 0x00,
    DOWN  = 0x01,
    LEFT  = 0x02,
    RIGHT = 0x03
};

enum class EnemyType : uint8_t {
    SKELETON = 0x01,
    ORC      = 0x02,
    VAMPIRE  = 0x03,
    SKULL    = 0x04
};

enum class EnemyState : uint8_t {
    NONE = 0x00, // sin estado especial (enemigos normales)
    RAGE = 0x01  // p.ej. el vampiro cuando muere su vampirita
};

enum class CropType : uint8_t {
    NONE        = 0x00,
    STRAWBERRY  = 0x01,
    GREEN_ONION = 0x02,
    POTATO      = 0x03,
    PUMPKIN     = 0x04
};

enum class ObjectType : uint8_t {
    CHEST      = 0x01,
    BED        = 0x02,
    FURNITURE  = 0x03,
    SPIKE_TRAP = 0x04
};

enum class ItemType : uint8_t {
    COAL   = 0x01,
    LAPIS  = 0x02,
    SILVER = 0x03,
    GOLD   = 0x04,
    MILK   = 0x05,
    EGG    = 0x06
};

enum class ActionType : uint8_t {
    USE_TOOL    = 0x01,
    INTERACT    = 0x02,
    GIVE_GIFT   = 0x03,
    SELECT_SLOT = 0x04
};

enum class ChatMessageType : uint8_t {
    PUBLIC      = 0x01, // broadcast a todos los jugadores (mensajes publicos)
    PRIVATE     = 0x02, // a un jugador puntual con @ (mensajes privados)
    NPC_COMMAND = 0x03, // comando a un comerciante, ej. /comprar vacas 2
    SYSTEM_INFO = 0x04  // aviso del sistema/servidor, ej. "El dia ha terminado."
};

#endif // PROTOCOL_ENUMS_H
