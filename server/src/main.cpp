#include <exception>
#include <iostream>
#include <string>

#include "server.h"

int main(int argc, char* argv[]) {
    if (argc < 2 || argc > 3) {
        std::cerr << "Uso: ./server <servicename> [directorio_de_mapas]\n";
        return 1;
    }

    try {
        // Por ahora se corre en la raiz del repo (ver README).
        const std::string maps_dir = (argc == 3) ? argv[2] : "assets/maps";
        ServerApp app(argv[1], maps_dir);
        return app.run();
    } catch (const std::exception& err) {
        std::cerr << err.what() << "\n";
        return 1;
    }
}
