#ifndef GAME_LIMITS_H
#define GAME_LIMITS_H

#include <cstddef>

// Limite del nombre de jugador (lo valida tanto el lobby como el game loop).
constexpr std::size_t MAX_PLAYER_NAME_LENGTH = 20;

// Longitud máxima del código de partida.
constexpr std::size_t MAX_MATCH_CODE_LENGTH = 32;

// Maximo de jugadores por partida (lo valida el game loop al hacer join).
constexpr std::size_t MAX_PLAYERS_PER_MATCH = 8;

constexpr std::size_t MAX_CHAT_MESSAGE_LENGTH = 200;

#endif  // GAME_LIMITS_H
