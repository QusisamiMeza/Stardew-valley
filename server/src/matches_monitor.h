#ifndef MATCHES_MONITOR_H
#define MATCHES_MONITOR_H

#include <map>
#include <memory>
#include <mutex>
#include <string>

#include "game/match.h"

// Monitor de partidas: encapsula el recurso compartido (el mapa de partidas)
// y su mutex. Sus metodos son las critical sections.
//
// Por ahora solo crea una partida por defecto a la que entran todos los
// clientes. La estructura (mapa) ya deja lugar a CREATE/JOIN/LIST: agregar
// create_game/join_game/list_games sin cambiar a los usuarios del monitor.
class MatchesMonitor {
public:
    MatchesMonitor();

    Match* get_default_match();

    void stop_all();
    void join_all();

    MatchesMonitor(const MatchesMonitor&) = delete;
    MatchesMonitor& operator=(const MatchesMonitor&) = delete;

private:
    static constexpr const char* DEFAULT_CODE = "default";

    std::mutex mtx;
    std::map<std::string, std::unique_ptr<Match>> matches;
};

#endif // MATCHES_MONITOR_H
