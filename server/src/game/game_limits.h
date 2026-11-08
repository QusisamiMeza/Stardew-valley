#ifndef GAME_LIMITS_H
#define GAME_LIMITS_H

#include <cstddef>

// Limite del nombre de jugador (lo valida tanto el lobby como el game loop).
constexpr std::size_t MAX_PLAYER_NAME_LENGTH = 20;

// Longitud máxima del código de partida.
constexpr std::size_t MAX_MATCH_CODE_LENGTH = 32;

constexpr std::size_t MAX_CHAT_MESSAGE_LENGTH = 200;

// Distancia para hablar con un NPC
constexpr float NPC_INTERACTION_REACH = 2.0f;

#endif  // GAME_LIMITS_H
