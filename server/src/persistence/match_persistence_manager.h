#ifndef MATCH_PERSISTENCE_MANAGER_H
#define MATCH_PERSISTENCE_MANAGER_H

#include <map>
#include <memory>
#include <string>

#include "../game/world.h"

#include "game_save.h"
#include "save_repository.h"

// Aisla el armado y guardado del estado de una partida en disco. No conoce el
// ciclo de juego: recibe el mundo, los jugadores pendientes y el metadata
// cuando corresponde persistir.
class MatchPersistenceManager {
public:
    explicit MatchPersistenceManager(std::shared_ptr<SaveRepository> saves);

    void persist(const GameSave& metadata, const World& world,
                 const std::map<std::string, PlayerSave>& pending_players,
                 const std::string& match_code);

    GameSave build_save(const GameSave& metadata, const World& world,
                        const std::map<std::string, PlayerSave>& pending_players,
                        const std::string& match_code) const;

private:
    std::shared_ptr<SaveRepository> saves;
};

#endif  // MATCH_PERSISTENCE_MANAGER_H
