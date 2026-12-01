#ifndef GAME_RENDERER_H
#define GAME_RENDERER_H

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "../chat/chat_box.h"
#include "../chest/chest_panel.h"
#include "../community_center/bundle_panel.h"
#include "../gift/gift_prompt.h"
#include "../hud/hud.h"
#include "../local_player.h"
#include "../settings/settings_menu.h"
#include "../sprites/player_sprite.h"
#include "../sprites/texture_manager.h"
#include "../world_map/map_landmark_painter.h"
#include "../world_map/map_player_painter.h"
#include "../world_map/world_map_data.h"
#include "../world_map/world_map_panel.h"
#include "map/map.h"
#include "messages/world_snapshot.h"

#include "animal_renderer.h"
#include "camera.h"
#include "crop_renderer.h"
#include "day_end_screen.h"
#include "day_night_overlay.h"
#include "death_screen.h"
#include "drawable.h"
#include "enemy_renderer.h"
#include "inventory_bar.h"
#include "map_renderer.h"
#include "mineral_renderer.h"
#include "name_tag_painter.h"
#include "object_renderer.h"
#include "projectile_renderer.h"
#include "text_renderer.h"
#include "trap_renderer.h"
#include "victory_screen.h"

class GameRenderer {
public:
    GameRenderer(SDL2pp::Renderer& renderer, const Map& map, const std::string& map_name,
                 uint32_t local_player_id);

    // Dibuja un frame completo, mundo e interfaz
    void render(const WorldSnapshot& snapshot, const Inventory& inventory,
                const CommunityCenterStatus& community);
    // Camara que sigue al jugador local
    const Camera& get_camera() const;
    // Chat del juego
    ChatBox& chat();
    // Menu de configuracion
    SettingsMenu& settings();
    // Panel de misiones del centro comunitario
    BundlePanel& bundles();
    // true si hay un NPC en point
    bool is_npc_at(const WorldSnapshot& snapshot, const WorldPoint& point) const;
    // true si hay un animal en point, solo en el establo
    bool is_animal_at(const WorldSnapshot& snapshot, const WorldPoint& point) const;
    // Mision cuyo cartel esta en point, nullopt si no hay
    std::optional<BundleType> bundle_at(const WorldSnapshot& snapshot,
                                        const WorldPoint& point) const;
    // Estado del modo regalo
    GiftPrompt& gift();
    // Otro jugador en point, nullopt si no hay
    std::optional<uint32_t> player_at(const WorldSnapshot& snapshot, const WorldPoint& point) const;
    // Casillero de la barra bajo (x, y), nullopt si no hay
    std::optional<uint8_t> inventory_slot_at(const Inventory& inventory, int x, int y) const;
    // true si hay un cultivo listo en point, solo en la granja
    bool is_ready_crop_at(const WorldSnapshot& snapshot, const WorldPoint& point) const;
    // Pantalla de victoria
    VictoryScreen& victory();
    // Pantalla de fin de dia
    DayEndScreen& day_end();
    // Panel del mapa del mundo
    WorldMapPanel& world_map();
    // Panel del cofre abierto
    ChestPanel& chest();
    // true si hay un cofre en point
    bool is_chest_at(const WorldSnapshot& snapshot, const WorldPoint& point) const;

private:
    SDL2pp::Renderer& renderer;
    TextureManager textures;
    SpriteCatalog sprites;
    AnimalRenderer animal_renderer;
    CropRenderer crop_renderer;
    EnemyRenderer enemy_renderer;
    ProjectileRenderer projectile_renderer;
    TrapRenderer trap_renderer;
    MineralRenderer mineral_renderer;
    ObjectRenderer object_renderer;
    TextRenderer text;
    NameTagPainter name_tags;
    ChatBox chat_box;
    SlotPainter slot_painter;
    InventoryBar inventory_bar;
    Hud hud;
    PlayerSprite player_sprite;
    MapRenderer map_renderer;
    DayNightOverlay day_night;
    LocalPlayer local_player;
    Camera camera;
    const Map& map;
    SettingsMenu settings_menu;
    BundlePanel bundle_panel;
    ChestPanel chest_panel;
    GiftPrompt gift_prompt;
    VictoryScreen victory_screen;
    DayEndScreen day_end_screen;
    WorldMapData world_map_data;
    MapLandmarkPainter map_landmarks;
    MapPlayerPainter map_players;
    WorldMapPanel world_map_panel;
    DeathScreen death_screen;

    void draw_player_names(const WorldSnapshot& snapshot, uint16_t zone_id);
    void draw_world(const WorldSnapshot& snapshot, const Zone* zone, uint16_t zone_id,
                    uint32_t now);
    void collect_players(const WorldSnapshot& snapshot, uint16_t zone_id, uint32_t now,
                         std::vector<Drawable>& drawables, std::vector<Drawable>& overlays);
    void collect_zone_specific(const WorldSnapshot& snapshot, const Zone& zone, uint32_t now,
                               std::vector<Drawable>& drawables, std::vector<Drawable>& overlays);
    void draw_ui(const WorldSnapshot& snapshot, const Inventory& inventory,
                 const CommunityCenterStatus& community, const std::optional<PlayerSnapshot>& me,
                 const Zone* zone, uint32_t now);
};

#endif
