#ifndef CONNECTION_H
#define CONNECTION_H

#include "connectionresult.h"

// Abre la ventana de Qt que pide host y port del servidor y devuelve lo ingresado.
// Qt se destruye completo al volver.
ConnectionResult runConnectionWindow(int argc, char* argv[]);

#endif  // CONNECTION_H
