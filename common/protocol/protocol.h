#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <cstdint>
#include <string>
#include <vector>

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
    JOIN_RESPONSE  = 0x81,
    WORLD_SNAPSHOT = 0x82,
    CHAT_BROADCAST = 0x83,
    DAY_ENDED      = 0x84,
    GAME_OVER      = 0x85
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
    USE_TOOL     = 0x01,
    INTERACT     = 0x02,
    GIVE_GIFT    = 0x03,
    SELECT_SLOT  = 0x04
};

enum class ChatMessageType : uint8_t {
    PUBLIC      = 0x01,
    PRIVATE     = 0x02,
    NPC_COMMAND = 0x03,
    SYSTEM_INFO = 0x04
};

// --- Input básico ---

struct MoveInputDTO {
    float dir_x;
    float dir_y;
};

// --- DTOs de salas y conexion ---

struct CreateGameDTO {
    std::string player_name;
    std::string game_name;
    std::string map_name;
};

struct JoinGameDTO {
    std::string player_name;
    std::string game_code;
};

struct JoinResponseDTO {
    JoinStatus status;
    uint32_t assigned_player_id;
    std::string game_code;
};

// --- Tipos y DTOs de acciones y chat ---

struct ActionDTO {
    ActionType type;
    float target_x;
    float target_y;
    uint32_t target_entity_id; // id de entidad (jugador para regalo, npc, etc)
    uint8_t item_slot;
};

struct ChatMessageDTO {
    ChatMessageType type;
    std::string sender_name;
    std::string target_name; // nombre del destinatario (con @ para PRIVATE o comerciante con comando)
    std::string message;
};

// --- DTOs de entidades del estado del juego ---

struct PlayerSnapshotDTO {
    uint32_t player_id;
    float pos_x;
    float pos_y;
    uint8_t health_percent;
    uint8_t energy_percent;
    Direction direction;
    uint8_t current_action;
    uint8_t equipped_item_id;
};

struct EnemySnapshotDTO {
    uint32_t enemy_id;
    EnemyType type;
    float pos_x;
    float pos_y;
    uint8_t health_percent;
    Direction direction;
    EnemyState state;
};

struct TileCropSnapshotDTO {
    uint16_t tile_x;
    uint16_t tile_y;
    CropType crop_type;
    uint8_t growth_stage; // seguro sean fases de 0 a N segun la planta
    bool is_tilled;
    bool is_watered;
};

struct DroppedItemSnapshotDTO {
    uint32_t entity_id;
    ItemType item_type;
    float pos_x;
    float pos_y;
};

struct WorldObjectSnapshotDTO {
    uint32_t object_id;
    ObjectType type;
    float pos_x;
    float pos_y;
};

struct ProjectileSnapshotDTO {
    uint32_t projectile_id;
    uint8_t type;
    float pos_x;
    float pos_y;
};

// --- Snapshot global del mundo ---

struct WorldSnapshotDTO {
    uint32_t current_tick;
    uint16_t game_time_minutes;
    uint8_t current_day;
    bool is_day_ending;

    std::vector<PlayerSnapshotDTO> players;
    std::vector<EnemySnapshotDTO> enemies;
    std::vector<TileCropSnapshotDTO> modified_tiles;
    std::vector<DroppedItemSnapshotDTO> dropped_items;
    std::vector<WorldObjectSnapshotDTO> objects;
    std::vector<ProjectileSnapshotDTO> projectiles;
};

#endif // PROTOCOL_H
