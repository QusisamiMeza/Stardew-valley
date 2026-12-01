#ifndef CONSTANTS_H
#define CONSTANTS_H

// game_render
#define TILE_SIZE 16

// player_sprite
#define SIZE_PLAYER 16
#define FRAME_WIDTH 16
#define FRAME_HEIGHT 32
#define SPRITE_SCALE 3
#define WALK_FRAME_MS 120
#define ACTION_MS 300  // DUPLICADO DE SERVER, MOVER A UN COMMON

// camera
#define TILE_SCREEN_PX (TILE_SIZE * SPRITE_SCALE)

// hud
#define HUD_BAR_SCALE 0.18f
#define HUD_CLOCK_SCALE 3.0f

// Duplica INVENTORY_SIZE del server (server/game/player.h), sacar a un common/
#define INVENTORY_SLOTS 9

#define SERVER_TICK_MS 62  // DUPLICADO DE SERVER, MOVER A UN COMMON

#endif
