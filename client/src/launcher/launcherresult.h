#ifndef LAUNCHERRESULT_H
#define LAUNCHERRESULT_H

#include <optional>
#include <string>

#include "messages.h"

enum class LauncherMode { Cancelled, Create, Join, Load };

struct CharacterLook {
    int hat = 0;  // 0 = sin sombrero
    int hair = 0;
    int shirt = 0;
    int pants = 0;
};

struct LauncherResult {
    LauncherMode mode = LauncherMode::Cancelled;
    std::string gameName;       // Create y Load
    std::string worldName;      // Create
    std::string joinCode;       // Join
    std::string characterName;  // Create y Join
    CharacterLook look;         // Create y Join

    std::optional<JoinResponse> joinResponse;
};

#endif  // LAUNCHERRESULT_H
