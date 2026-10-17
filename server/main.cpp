#include <exception>
#include <iostream>

#include "server.h"

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Uso: ./server <servicename>\n";
        return 1;
    }

    try {
        ServerApp app(argv[1]);
        return app.run();
    } catch (const std::exception& err) {
        std::cerr << err.what() << "\n";
        return 1;
    }
}
