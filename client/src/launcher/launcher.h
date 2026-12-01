#ifndef LAUNCHER_H
#define LAUNCHER_H

#include "launcherresult.h"

class ClientNetwork;

// Muestra el launcher y devuelve lo que eligio el jugador
LauncherResult runLauncher(int argc, char* argv[], ClientNetwork& network);

#endif  // LAUNCHER_H
