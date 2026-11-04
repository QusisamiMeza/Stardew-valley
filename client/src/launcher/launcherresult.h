#ifndef LAUNCHERRESULT_H
#define LAUNCHERRESULT_H

#include <optional>
#include <string>

#include "game_types.h"
#include "messages.h"

enum class LauncherMode { Cancelled, Create, Join, Load };
struct LauncherResult {
    LauncherMode mode = LauncherMode::Cancelled;
    std::string gameName;       // Create y Load
    std::string worldName;      // Create
    std::string joinCode;       // Join
    std::string characterName;  // Create y Join
    PlayerAppearance look;      // Create y Join

    std::optional<JoinResponse> joinResponse;
};

#endif  // LAUNCHERRESULT_H
