#ifndef LAUNCHER_H
#define LAUNCHER_H

#include "launcherresult.h"

// Abre las ventanas de Qt y devuelve lo que eligió el usuario.
// Qt se destruye completo al volver.
LauncherResult runLauncher(int argc, char* argv[]);

#endif  // LAUNCHER_H
